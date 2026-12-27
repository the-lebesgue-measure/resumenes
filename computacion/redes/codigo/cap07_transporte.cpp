// Capítulo 7: transporte.
// UDP con pseudocabecera, máquina de estados de TCP explorada por completo,
// flujo fiable sobre una red que pierde, duplica y desordena, control de flujo,
// Nagle, temporizadores, PAWS, confirmaciones de QUIC, RPC y RTP.
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using Gen = std::mt19937;
int azar(Gen& g, int n) { return static_cast<int>(g() % static_cast<unsigned>(n)); }
bool ocurre(Gen& g, double p) { return std::uniform_real_distribution<>{0, 1}(g) < p; }
using Bytes = std::vector<std::uint8_t>;

// ---------- UDP ----------
void pon16(Bytes& b, unsigned v) {
    b.push_back(static_cast<std::uint8_t>(v >> 8));
    b.push_back(static_cast<std::uint8_t>(v & 0xff));
}
unsigned lee16(const Bytes& b, std::size_t i) { return static_cast<unsigned>(b[i] << 8 | b[i + 1]); }

std::uint16_t suma_internet(const Bytes& b) {
    std::uint32_t s = 0;
    for (std::size_t i = 0; i < b.size(); i += 2) {
        s += static_cast<std::uint32_t>(b[i] << 8 | (i + 1 < b.size() ? b[i + 1] : 0));
        s = (s & 0xffff) + (s >> 16);
    }
    return static_cast<std::uint16_t>(~s & 0xffff);
}

// Origen, destino, protocolo (17) y longitud: no viajan en UDP, solo se suman.
Bytes con_pseudocabecera(std::uint32_t origen, std::uint32_t destino, const Bytes& udp) {
    Bytes b;
    for (const auto ip : {origen, destino}) { pon16(b, ip >> 16); pon16(b, ip & 0xffff); }
    pon16(b, 17);
    pon16(b, static_cast<unsigned>(udp.size()));
    b.insert(b.end(), udp.begin(), udp.end());
    return b;
}

Bytes datagrama_udp(std::uint32_t origen, std::uint32_t destino, unsigned p_origen, unsigned p_destino,
                    const Bytes& datos) {
    Bytes u;
    pon16(u, p_origen);
    pon16(u, p_destino);
    pon16(u, static_cast<unsigned>(8 + datos.size()));
    pon16(u, 0);
    u.insert(u.end(), datos.begin(), datos.end());
    unsigned s = suma_internet(con_pseudocabecera(origen, destino, u));
    if (s == 0) s = 0xffff; // 0 significa «sin suma»; en complemento a uno, 0xffff vale lo mismo
    u[6] = static_cast<std::uint8_t>(s >> 8);
    u[7] = static_cast<std::uint8_t>(s & 0xff);
    return u;
}

class ReceptorUdp {
public:
    ReceptorUdp(std::uint32_t ip, std::size_t capacidad) : ip_{ip}, capacidad_{capacidad} {}
    void abre(unsigned puerto) { colas_[puerto]; }
    bool recibe(std::uint32_t origen, const Bytes& u) {
        if (u.size() < 8 || lee16(u, 4) != u.size()) return false;
        if (lee16(u, 6) != 0 && suma_internet(con_pseudocabecera(origen, ip_, u)) != 0) return false;
        const auto it = colas_.find(lee16(u, 2));
        if (it == colas_.end() || it->second.size() == capacidad_) return false; // sin control de flujo
        it->second.emplace_back(u.begin() + 8, u.end());
        return true;
    }
    std::optional<Bytes> lee(unsigned puerto) {
        auto& c = colas_.at(puerto);
        if (c.empty()) return std::nullopt;
        Bytes b = c.front();
        c.pop_front();
        return b;
    }

private:
    std::uint32_t ip_;
    std::size_t capacidad_;
    std::map<unsigned, std::deque<Bytes>> colas_;
};

void prueba_udp(Gen& g) {
    constexpr std::uint32_t A = 0x0a000001, B = 0x0a000002, C = 0x0a000003;
    ReceptorUdp r{B, 2};
    r.abre(53);
    r.abre(69);
    const Bytes hola{'h', 'o', 'l', 'a', '!'}; // longitud impar
    const auto u = datagrama_udp(A, B, 4000, 53, hola);
    assert(r.recibe(A, u) && r.recibe(A, u) && !r.recibe(A, u)); // cola llena: se descarta
    assert(r.lee(53) == hola && !r.lee(69));
    assert(!r.recibe(A, datagrama_udp(A, B, 4000, 80, hola)));   // puerto cerrado
    assert(!r.recibe(A, datagrama_udp(A, C, 4000, 69, hola)));   // iba dirigido a C
    for (int k = 0; k < 2000; ++k) {                             // todo error de un bit se detecta
        auto v = datagrama_udp(A, B, 4000, 69, hola);
        const auto bit = static_cast<std::size_t>(azar(g, static_cast<int>(v.size()) * 8));
        v[bit / 8] = static_cast<std::uint8_t>(v[bit / 8] ^ (1u << (bit % 8)));
        assert(!r.recibe(A, v));
    }
}

// ---------- Máquina de estados de TCP ----------
enum class E { LISTEN, SYN_SENT, SYN_RECD, ESTABLISHED, FIN_WAIT_1, FIN_WAIT_2, CLOSING, TIME_WAIT,
               CLOSE_WAIT, LAST_ACK, CLOSED };
enum class S { SYN, SYN_ACK, ACK_SYN, FIN, ACK_FIN, FIN_ACK }; // FIN_ACK: FIN que además confirma el FIN ajeno

struct Paso { E estado; std::vector<S> envia; };

std::optional<Paso> llega(E e, S s) {
    using enum E;
    switch (e) {
    case LISTEN:
        if (s == S::SYN) return Paso{SYN_RECD, {S::SYN_ACK}};
        break;
    case SYN_SENT:
        if (s == S::SYN) return Paso{SYN_RECD, {S::SYN_ACK}}; // apertura simultánea
        if (s == S::SYN_ACK) return Paso{ESTABLISHED, {S::ACK_SYN}};
        break;
    case SYN_RECD:
        if (s == S::ACK_SYN || s == S::SYN_ACK) return Paso{ESTABLISHED, {}};
        break;
    case ESTABLISHED:
        if (s == S::FIN) return Paso{CLOSE_WAIT, {S::ACK_FIN}};
        break;
    case FIN_WAIT_1:
        if (s == S::ACK_SYN || s == S::SYN_ACK) return Paso{FIN_WAIT_1, {}};
        if (s == S::ACK_FIN) return Paso{FIN_WAIT_2, {}};
        if (s == S::FIN) return Paso{CLOSING, {S::ACK_FIN}};
        if (s == S::FIN_ACK) return Paso{TIME_WAIT, {S::ACK_FIN}};
        break;
    case FIN_WAIT_2:
        if (s == S::FIN) return Paso{TIME_WAIT, {S::ACK_FIN}};
        break;
    case CLOSING:
        if (s == S::ACK_FIN) return Paso{TIME_WAIT, {}};
        break;
    case LAST_ACK:
        if (s == S::ACK_FIN) return Paso{CLOSED, {}};
        break;
    default: break;
    }
    return std::nullopt;
}

struct Global { // dos extremos y los segmentos en vuelo en cada sentido, en orden y sin pérdidas
    std::array<E, 2> e{E::LISTEN, E::LISTEN};
    std::array<std::vector<S>, 2> hacia;
    auto operator<=>(const Global&) const = default;
};

void prueba_estados() {
    std::set<Global> vistos;
    std::queue<Global> cola;
    std::set<E> estados;
    std::set<std::pair<E, E>> finales, arcos;
    bool establecidos = false;
    const auto visita = [&](const Global& x) { if (vistos.insert(x).second) cola.push(x); };
    visita({});
    while (!cola.empty()) {
        const Global x = cola.front();
        cola.pop();
        bool avanza = false;
        establecidos |= x.e[0] == E::ESTABLISHED && x.e[1] == E::ESTABLISHED;
        for (std::size_t i = 0; i < 2; ++i) {
            estados.insert(x.e[i]);
            const auto pasa = [&](Global y, E nuevo, const std::vector<S>& envia) {
                arcos.insert({y.e[i], nuevo});
                y.e[i] = nuevo;
                y.hacia[1 - i].insert(y.hacia[1 - i].end(), envia.begin(), envia.end());
                visita(y);
                avanza = true;
            };
            // La aplicación abre o cierra.
            if (x.e[i] == E::LISTEN) pasa(x, E::SYN_SENT, {S::SYN});
            if (x.e[i] == E::ESTABLISHED || x.e[i] == E::SYN_RECD) pasa(x, E::FIN_WAIT_1, {S::FIN});
            if (x.e[i] == E::CLOSE_WAIT) pasa(x, E::LAST_ACK, {S::FIN});
            // Llega un segmento. No hay ninguna recepción sin respuesta prevista.
            if (!x.hacia[i].empty()) {
                Global y = x;
                const S s = y.hacia[i].front();
                y.hacia[i].erase(y.hacia[i].begin());
                const auto p = llega(x.e[i], s);
                assert(p);
                pasa(y, p->estado, p->envia);
                if (x.e[i] == E::ESTABLISHED && s == S::FIN) // la aplicación cierra antes del ACK retrasado
                    pasa(y, E::LAST_ACK, {S::FIN_ACK});
            }
        }
        if (!avanza) finales.insert({x.e[0], x.e[1]});
    }
    assert(estados.size() == 11 && establecidos);
    // Nunca se bloquea: siempre acaban en CLOSED y TIME_WAIT, o ambos en TIME_WAIT.
    using P = std::pair<E, E>;
    assert((finales == std::set<P>{{E::TIME_WAIT, E::CLOSED}, {E::CLOSED, E::TIME_WAIT}, {E::TIME_WAIT, E::TIME_WAIT}}));
    assert(arcos.contains({E::FIN_WAIT_1, E::TIME_WAIT}) && arcos.contains({E::CLOSING, E::TIME_WAIT}));
}

// Números de secuencia de una conexión: SYN y FIN cuentan como un byte.
void prueba_numeros() {
    constexpr std::uint32_t isn_a = 1000, isn_b = 7000;
    std::uint32_t a = isn_a + 1, b = isn_b + 1; // tras los SYN
    for (const std::string t : {"abc", "defg", "foobar"}) a += static_cast<std::uint32_t>(t.size());
    assert(a == 1014);
    b += 5; // "hello"
    assert(b == 7006);
    a += 7; // "goodbye"
    assert(a - isn_a == 21 && a + 1 - isn_a == 22); // ACK del FIN de A
}

// ---------- Flujo fiable con ventana deslizante ----------
// Comparación circular: válida mientras la distancia sea menor que 2^31.
std::int32_t dif(std::uint32_t a, std::uint32_t b) { return static_cast<std::int32_t>(a - b); }

using Bloque = std::pair<std::uint32_t, std::uint32_t>; // [primero, siguiente)
struct Datos { std::uint32_t sec{}; Bytes b; };
struct Ack { std::uint32_t ack{}; std::uint32_t ventana{}; std::vector<Bloque> sack; };

class Receptor {
public:
    Receptor(std::uint32_t isn, std::size_t capacidad, std::size_t mss, bool evita_ventana_tonta = true)
        : sig_{isn}, borde_{isn + static_cast<std::uint32_t>(capacidad)}, capacidad_{capacidad},
          umbral_{evita_ventana_tonta ? std::min(mss, capacidad / 2) : 1} {}

    void recibe(const Datos& d) {
        for (std::size_t k = 0; k < d.b.size(); ++k) {
            const auto s = d.sec + static_cast<std::uint32_t>(k);
            const auto pos = dif(s, sig_);
            if (pos < 0 || dif(s, borde_) >= 0) continue; // duplicado, o fuera de la ventana
            if (futuros_.size() <= static_cast<std::size_t>(pos)) futuros_.resize(static_cast<std::size_t>(pos) + 1);
            futuros_[static_cast<std::size_t>(pos)] = d.b[k];
        }
        while (!futuros_.empty() && futuros_.front()) {
            listos_.push_back(*futuros_.front());
            futuros_.pop_front();
            ++sig_;
        }
        assert(listos_.size() + futuros_.size() <= capacidad_);
    }
    Ack confirma() {
        // El borde derecho nunca retrocede, y solo avanza si el salto merece la pena.
        const auto posible = sig_ + static_cast<std::uint32_t>(capacidad_ - listos_.size());
        assert(dif(posible, borde_) >= 0);
        if (dif(posible, borde_) >= static_cast<std::int32_t>(umbral_)) borde_ = posible;
        Ack a{sig_, borde_ - sig_, {}};
        for (std::size_t i = 0; i < futuros_.size(); ++i) {
            if (!futuros_[i]) continue;
            const auto s = sig_ + static_cast<std::uint32_t>(i);
            if (!a.sack.empty() && a.sack.back().second == s) ++a.sack.back().second;
            else a.sack.push_back({s, s + 1});
        }
        return a;
    }
    std::size_t lee(std::size_t n, Bytes& destino) {
        n = std::min(n, listos_.size());
        for (std::size_t i = 0; i < n; ++i) { destino.push_back(listos_.front()); listos_.pop_front(); }
        return n;
    }

private:
    std::uint32_t sig_, borde_;
    std::size_t capacidad_, umbral_;
    std::deque<std::uint8_t> listos_;                 // en orden, sin leer
    std::deque<std::optional<std::uint8_t>> futuros_; // a partir de sig_, con huecos
};

enum class Estrategia { pesimista, optimista, sack };

class Emisor {
public:
    Emisor(std::uint32_t isn, Bytes datos, std::size_t mss, std::uint32_t ventana, int plazo, Estrategia e)
        : base_{isn}, una_{isn}, sig_{isn}, max_{isn}, borde_{isn + ventana}, datos_{std::move(datos)}, mss_{mss},
          plazo_{plazo}, est_{e} {}

    bool acabado() const { return una_ == fin(); }
    int retransmitidos() const { return retransmitidos_; }
    int sondeos() const { return sondeos_; }

    void recibe(const Ack& a, int t, std::vector<Datos>& red) {
        const auto nuevo_borde = a.ack + a.ventana;
        if (dif(nuevo_borde, borde_) > 0) borde_ = nuevo_borde;
        if (dif(a.ack, una_) >= 0) sack_ = a.sack; // un ACK atrasado no dice nada nuevo
        if (dif(a.ack, una_) <= 0) return;
        una_ = a.ack;
        if (dif(sig_, una_) < 0) sig_ = una_;
        if (dif(max_, una_) < 0) max_ = una_;
        reloj_ = t;
        // Tras un vencimiento, cada ACK parcial descubre la pérdida siguiente.
        if (recupera_ && dif(una_, *recupera_) >= 0) recupera_.reset();
        if (recupera_ && est_ == Estrategia::optimista) reenvia(una_, std::min(tam(una_), max_ - una_), red);
    }
    void avanza(int t, std::vector<Datos>& red) {
        if (acabado()) return;
        if (una_ != max_ && t - reloj_ >= plazo_) { // vence el temporizador
            reloj_ = t;
            recupera_ = max_;
            if (est_ == Estrategia::pesimista) sig_ = una_;
            else if (est_ == Estrategia::optimista || sack_.empty()) reenvia(una_, std::min(tam(una_), max_ - una_), red);
            else {
                auto s = una_; // solo los huecos anteriores a lo ya recibido
                for (const auto& [primero, siguiente] : sack_) {
                    for (; dif(s, primero) < 0; s += std::min(tam(s), primero - s))
                        reenvia(s, std::min(tam(s), primero - s), red);
                    s = siguiente;
                }
            }
        }
        if (una_ == max_ && una_ == borde_ && t - reloj_ >= plazo_) { // ventana cero: sondeo de 1 byte
            reloj_ = t;
            ++sondeos_;
            red.push_back(trozo(una_, 1));
            return;
        }
        while (sig_ != fin() && dif(borde_, sig_) > 0) {
            const auto n = std::min(tam(sig_), borde_ - sig_);
            if (una_ == max_) reloj_ = t;
            if (dif(sig_, max_) < 0) ++retransmitidos_;
            red.push_back(trozo(sig_, n));
            sig_ += n;
            if (dif(sig_, max_) > 0) max_ = sig_;
        }
    }

private:
    std::uint32_t fin() const { return base_ + static_cast<std::uint32_t>(datos_.size()); }
    std::uint32_t tam(std::uint32_t s) const { return std::min(static_cast<std::uint32_t>(mss_), fin() - s); }
    Datos trozo(std::uint32_t s, std::uint32_t n) const {
        const auto i = datos_.begin() + static_cast<std::ptrdiff_t>(s - base_);
        return {s, Bytes(i, i + static_cast<std::ptrdiff_t>(n))};
    }
    void reenvia(std::uint32_t s, std::uint32_t n, std::vector<Datos>& red) {
        ++retransmitidos_;
        red.push_back(trozo(s, n));
    }

    std::uint32_t base_, una_, sig_, max_, borde_; // max_: lo más lejos que se ha enviado
    Bytes datos_;
    std::size_t mss_;
    int plazo_, reloj_ = 0, retransmitidos_ = 0, sondeos_ = 0;
    Estrategia est_;
    std::vector<Bloque> sack_;
    std::optional<std::uint32_t> recupera_;
};

struct Red { double pierde = 0, duplica = 0; int retardo = 5, desorden = 0; };
struct Final { int tiempo = 0, retransmitidos = 0, sondeos = 0; Bytes recibido; std::vector<std::size_t> tamanos; };

struct Prueba {
    std::uint32_t isn = 0;
    std::size_t mss = 100, buffer = 1000;
    int plazo = 40;
    Estrategia estrategia = Estrategia::pesimista;
    Red red;
    bool evita_ventana_tonta = true;
    std::vector<int> pierde;                  // segmentos de datos que se pierden, por orden de envío
    int lee_cada = 1, lee_bytes = 1 << 20;    // ritmo de la aplicación receptora
};

Final transfiere(const Bytes& datos, const Prueba& p, Gen& g) {
    Emisor em{p.isn, datos, p.mss, static_cast<std::uint32_t>(p.buffer), p.plazo, p.estrategia};
    Receptor re{p.isn, p.buffer, p.mss, p.evita_ventana_tonta};
    std::multimap<int, Datos> ida;
    std::multimap<int, Ack> vuelta;
    Final f;
    int enviados = 0;
    const auto manda = [&](auto& cable, const auto& x, int t) {
        const int copias = (ocurre(g, p.red.pierde) ? 0 : 1) + (ocurre(g, p.red.duplica) ? 1 : 0);
        for (int k = 0; k < copias; ++k)
            cable.insert({t + p.red.retardo + (p.red.desorden ? azar(g, p.red.desorden) : 0), x});
    };
    for (int t = 0;; ++t) {
        assert(t < 5'000'000);
        std::vector<Datos> salen;
        for (; !vuelta.empty() && vuelta.begin()->first <= t; vuelta.erase(vuelta.begin()))
            em.recibe(vuelta.begin()->second, t, salen);
        em.avanza(t, salen);
        for (const auto& d : salen) {
            f.tamanos.push_back(d.b.size());
            if (std::ranges::find(p.pierde, enviados++) == p.pierde.end()) manda(ida, d, t);
        }
        for (; !ida.empty() && ida.begin()->first <= t; ida.erase(ida.begin())) {
            re.recibe(ida.begin()->second);
            if (t % p.lee_cada == 0) re.lee(static_cast<std::size_t>(p.lee_bytes), f.recibido);
            manda(vuelta, re.confirma(), t);
        }
        if (t % p.lee_cada == 0) re.lee(static_cast<std::size_t>(p.lee_bytes), f.recibido);
        if (em.acabado() && f.recibido.size() == datos.size()) {
            f.tiempo = t;
            break;
        }
    }
    f.retransmitidos = em.retransmitidos();
    f.sondeos = em.sondeos();
    return f;
}

Bytes al_azar(Gen& g, int n) {
    Bytes b(static_cast<std::size_t>(n));
    for (auto& x : b) x = static_cast<std::uint8_t>(g() & 0xff);
    return b;
}

void prueba_flujo(Gen& g) {
    // 300 transferencias por una red mala, con el número de secuencia a punto de dar la vuelta.
    for (int k = 0; k < 300; ++k) {
        const auto datos = al_azar(g, 1 + azar(g, 6000));
        Prueba p;
        p.isn = 0xffffffffu - static_cast<std::uint32_t>(azar(g, 3000));
        p.mss = static_cast<std::size_t>(1 + azar(g, 200));
        p.buffer = p.mss + static_cast<std::size_t>(azar(g, 1500));
        p.estrategia = static_cast<Estrategia>(k % 3);
        p.red = {0.15, 0.1, 5, 15};
        p.lee_cada = 1 + azar(g, 20);
        p.lee_bytes = 1 + azar(g, 400);
        assert(transfiere(datos, p, g).recibido == datos);
    }
    // Se pierden k segmentos seguidos de una ventana de 20.
    const auto datos = al_azar(g, 2000);
    for (int k = 2; k <= 10; ++k) {
        Prueba p;
        p.buffer = 2000;
        for (int i = 0; i < k; ++i) p.pierde.push_back(5 + i);
        p.estrategia = Estrategia::pesimista;
        const auto pes = transfiere(datos, p, g);
        p.estrategia = Estrategia::optimista;
        const auto opt = transfiere(datos, p, g);
        p.estrategia = Estrategia::sack;
        const auto sel = transfiere(datos, p, g);
        assert(pes.retransmitidos == 15 && opt.retransmitidos == k && sel.retransmitidos == k);
        assert(pes.tiempo == sel.tiempo && opt.tiempo == sel.tiempo + (k - 1) * 10); // un RTT por pérdida
    }
    // El receptor no lee hasta t = 600: la ventana se cierra y el emisor sondea.
    Prueba lento;
    lento.lee_cada = 600;
    const auto f = transfiere(al_azar(g, 1500), lento, g);
    assert(f.sondeos > 0 && f.retransmitidos == 0);
}

void prueba_ventana_tonta(Gen& g) {
    Prueba p;
    p.mss = 100;
    p.red.retardo = 5;
    p.lee_cada = 10; // un RTT
    p.lee_bytes = 10;
    const auto datos = al_azar(g, 4000);
    // Segmentos con datos, sin contar los sondeos de 1 byte.
    const auto segmentos = [&](bool evita) {
        p.evita_ventana_tonta = evita;
        const auto f = transfiere(datos, p, g);
        assert(f.recibido == datos);
        return static_cast<int>(f.tamanos.size()) - f.sondeos;
    };
    const int tonta = segmentos(false), corregida = segmentos(true);
    assert(tonta > 300 && corregida < 50); // 4000 bytes son 40 segmentos completos
}

// ---------- Nagle ----------
// Cada 100 ms la aplicación escribe una letra; RTT de 501 ms. Devuelve lo que lleva cada segmento.
std::vector<std::string> escribe_letras(int letras, bool nagle, int rtt = 501, int cada = 100) {
    std::vector<std::string> enviados;
    std::string pendiente;
    int ack = -1; // instante en que se confirmará lo que está en vuelo
    for (int t = 0, i = 0; i < letras || !pendiente.empty(); ++t) {
        if (i < letras && t % cada == 0) pendiente += static_cast<char>('a' + i++ % 26);
        if (ack >= 0 && t >= ack) ack = -1;
        if (!pendiente.empty() && (!nagle || ack < 0)) {
            enviados.push_back(pendiente);
            pendiente.clear();
            ack = t + rtt;
        }
    }
    return enviados;
}

void prueba_nagle() {
    const auto s = escribe_letras(11, true);
    assert((s == std::vector<std::string>{"a", "bcdef", "ghijk"}));
    assert(escribe_letras(11, false).size() == 11);
}

// ---------- Plazo de retransmisión ----------
struct RtoOriginal { // y Karn/Partridge
    double estimado, alfa = 0.875;
    void muestra(double r) { estimado = alfa * estimado + (1 - alfa) * r; }
    double plazo() const { return 2 * estimado; }
};
struct RtoJacobson {
    double estimado, desviacion = 0, delta = 0.125;
    void muestra(double r) {
        const double d = r - estimado;
        estimado += delta * d;
        desviacion += delta * (std::abs(d) - desviacion);
    }
    double plazo() const { return estimado + 4 * desviacion; }
};
struct RtoEntero { // las dos variables se guardan multiplicadas por 8
    int estimado, desviacion = 0;
    int muestra(int r) {
        r -= estimado >> 3;
        estimado += r;
        r = std::abs(r);
        r -= desviacion >> 3;
        desviacion += r;
        return (estimado >> 3) + (desviacion >> 1);
    }
};

void prueba_plazos(Gen& g) {
    std::normal_distribution<> estable{100, 1}, variable{100, 40};
    const auto prematuros = [&](auto& dist) {
        RtoOriginal o{100};
        RtoJacobson j{100};
        int po = 0, pj = 0;
        double suma_j = 0;
        for (int i = 0; i < 20000; ++i) {
            const double r = std::max(1.0, dist(g));
            po += r > o.plazo();
            pj += r > j.plazo();
            suma_j += j.plazo();
            o.muestra(r);
            j.muestra(r);
        }
        return std::tuple{po, pj, suma_j / 20000};
    };
    const auto [e_o, e_j, media_e] = prematuros(estable);
    const auto [v_o, v_j, media_v] = prematuros(variable);
    assert(e_o == 0 && media_e < 105);      // red estable: plazo ajustado, no 200
    assert(v_j < v_o / 2 && media_v > 200); // red variable: menos vencimientos prematuros
    assert(e_j < 200);

    RtoEntero n{100 << 3};
    RtoJacobson x{100};
    std::uniform_int_distribution<> u{50, 400};
    for (int i = 0; i < 5000; ++i) {
        const int r = u(g);
        x.muestra(r);
        assert(std::abs(n.muestra(r) - x.plazo()) < 6); // error de redondeo
    }

    // Desviación media de una normal: sqrt(2/pi) sigma. Cuatro son 3,19 sigma, no 5.
    std::normal_distribution<> z{0, 1};
    double m = 0;
    int fuera = 0;
    constexpr int N = 1'000'000;
    const double limite = 4 * std::sqrt(2 / std::acos(-1.0));
    for (int i = 0; i < N; ++i) {
        const double v = z(g);
        m += std::abs(v);
        fuera += v > limite;
    }
    assert(std::abs(m / N - 0.798) < 0.003 && std::abs(limite - 3.19) < 0.01);
    assert(fuera > 500 && fuera < 950); // 1 - Phi(3,19) = 7,1e-4
}

// ---------- Vuelta de los números de secuencia ----------
double segundos_hasta_la_vuelta(double bps) { return std::ldexp(8.0, 32) / bps; }

struct Paws { // descarta lo que lleve una marca de tiempo anterior a la última aceptada
    std::uint32_t reciente;
    bool acepta(std::uint32_t marca) {
        if (dif(marca, reciente) < 0) return false;
        reciente = marca;
        return true;
    }
};

void prueba_vuelta() {
    assert(std::abs(segundos_hasta_la_vuelta(1.5e6) / 3600 - 6.4) < 0.05);
    assert(std::abs(segundos_hasta_la_vuelta(1e10) - 3.4) < 0.05);
    assert(std::abs(std::ldexp(8.0, 32) / 60 / 1e6 - 573) < 1); // Mbps para dar la vuelta en 60 s
    Paws p{0xfffffff0u};
    assert(p.acepta(0xfffffffeu) && p.acepta(3) && !p.acepta(0xfffffffeu)); // el reloj también da la vuelta
    // Escala: un campo de 5888 con factor 2^6 son 256 segmentos de 1472 bytes.
    assert(5888 << 6 == 256 * 1472);
}

// ---------- QUIC ----------
struct AckQuic { int mayor{}; std::vector<std::pair<int, int>> tramos; }; // (recibidos, hueco siguiente)

AckQuic resume(const std::set<int>& r) {
    AckQuic a{*r.rbegin(), {}};
    for (int n = a.mayor; n >= *r.begin();) {
        int llegados = 0, hueco = 0;
        while (r.contains(n)) { ++llegados; --n; }
        while (n >= *r.begin() && !r.contains(n)) { ++hueco; --n; }
        a.tramos.push_back({llegados, hueco});
    }
    return a;
}
std::set<int> expande(const AckQuic& a) {
    std::set<int> r;
    int n = a.mayor;
    for (const auto& [llegados, hueco] : a.tramos) {
        for (int i = 0; i < llegados; ++i) r.insert(n--);
        n -= hueco;
    }
    return r;
}

// n paquetes, uno por trama, repartidos en turno entre varios flujos. Falta uno.
// Cuenta los que puede entregar el receptor antes de la retransmisión.
int entregables(int n, int flujos, int perdido) {
    int c = 0;
    for (int i = 0; i < n; ++i) c += i < perdido || i % flujos != perdido % flujos;
    return c;
}

void prueba_quic(Gen& g) {
    for (int k = 0; k < 500; ++k) {
        std::set<int> r;
        for (int i = 0; i < 1 + azar(g, 60); ++i) r.insert(azar(g, 100));
        assert(expande(resume(r)) == r);
    }
    assert(entregables(20, 1, 4) == 4);  // un solo flujo de bytes, como TCP
    assert(entregables(20, 5, 4) == 16); // cinco flujos: solo espera el afectado
}

// ---------- RPC ----------
struct Peticion { int arranque{}, canal{}, num{}; };
struct Respuesta { int arranque{}, canal{}, num{}, valor{}; };

class Servidor { // el procedimiento incrementa un contador: no es idempotente
public:
    explicit Servidor(bool recuerda) : recuerda_{recuerda} {}
    int contador = 0;
    std::optional<Respuesta> atiende(const Peticion& p) {
        if (!recuerda_) return Respuesta{p.arranque, p.canal, p.num, ++contador};
        auto& ult = ultimo_[p.canal];
        const std::pair id{p.arranque, p.num};
        if (ult && id < std::pair{ult->arranque, ult->num}) return std::nullopt; // duplicado antiguo
        if (!ult || id > std::pair{ult->arranque, ult->num}) ult = Respuesta{p.arranque, p.canal, p.num, ++contador};
        return ult; // la petición siguiente del canal confirma la respuesta anterior
    }

private:
    bool recuerda_;
    std::map<int, std::optional<Respuesta>> ultimo_;
};

// Hace n llamadas por varios canales, con pérdidas y peticiones viejas que reaparecen.
int llama(Servidor& s, int n, int canales, Gen& g) {
    std::vector<int> num(static_cast<std::size_t>(canales), 0);
    std::vector<Peticion> viejas;
    int intentos = 0;
    for (int i = 0; i < n; ++i) {
        const int c = i % canales;
        const Peticion p{0, c, num[static_cast<std::size_t>(c)]++};
        for (bool hecho = false; !hecho;) {
            ++intentos;
            viejas.push_back(p);
            if (ocurre(g, 0.1)) s.atiende(viejas[static_cast<std::size_t>(azar(g, static_cast<int>(viejas.size())))]);
            if (ocurre(g, 0.3)) continue; // se pierde la petición
            const auto r = s.atiende(p);
            hecho = r && r->num == p.num && !ocurre(g, 0.3); // o se pierde la respuesta
        }
    }
    return intentos;
}

// Fack de DCE-RPC: último en orden y un bit por cada fragmento posterior.
std::pair<int, std::uint32_t> fack(const std::set<int>& r) {
    int orden = -1;
    while (r.contains(orden + 1)) ++orden;
    std::uint32_t v = 0;
    for (const int f : r) if (f > orden) v |= 1u << (f - orden - 1);
    return {orden, v};
}

void prueba_rpc(Gen& g) {
    Servidor sin{false}, con{true};
    llama(sin, 1000, 4, g);
    llama(con, 1000, 4, g);
    assert(sin.contador > 1000 && con.contador == 1000);

    // El cliente se reinicia y vuelve a numerar desde 0: sin identificador de arranque, se confunde.
    Servidor s{true};
    assert(s.atiende({0, 0, 0})->valor == 1);
    assert(s.atiende({0, 0, 0})->valor == 1); // tomada por duplicado: respuesta de otra llamada
    assert(s.atiende({1, 0, 0})->valor == 2); // con el arranque siguiente, es nueva

    std::set<int> f;
    for (int i = 0; i <= 20; ++i) f.insert(i);
    f.insert({23, 25, 26});
    assert((fack(f) == std::pair<int, std::uint32_t>{20, 0b110100}));
}

// ---------- RTP ----------
struct Rtp { bool marca{}; std::uint8_t tipo{}; std::uint16_t sec{}; std::uint32_t tiempo{}, ssrc{}; std::vector<std::uint32_t> csrc; };

Bytes cabecera_rtp(const Rtp& r) {
    Bytes b;
    b.push_back(static_cast<std::uint8_t>(2 << 6 | r.csrc.size())); // versión 2, sin relleno ni extensión
    b.push_back(static_cast<std::uint8_t>((r.marca ? 0x80 : 0) | (r.tipo & 0x7f)));
    pon16(b, r.sec);
    for (const auto v : {r.tiempo, r.ssrc}) { pon16(b, v >> 16); pon16(b, v & 0xffff); }
    for (const auto v : r.csrc) { pon16(b, v >> 16); pon16(b, v & 0xffff); }
    return b;
}

double fluctuacion(const std::vector<double>& salidas, const std::vector<double>& llegadas, bool absoluto) {
    double j = 0;
    for (std::size_t i = 1; i < salidas.size(); ++i) {
        const double d = (llegadas[i] - llegadas[i - 1]) - (salidas[i] - salidas[i - 1]);
        j += ((absoluto ? std::abs(d) : d) - j) / 16;
    }
    return j;
}

void prueba_rtp(Gen& g) {
    assert(cabecera_rtp({true, 0, 1, 160, 7, {}}).size() == 12);
    assert(cabecera_rtp({false, 0, 2, 320, 7, {1, 2}}).size() == 4 * (3 + 2));
    assert(10'000 / 125 == 80 && 20 * 8000 / 1000 == 160); // marcas entre paquetes de 10 y 20 ms

    std::vector<double> salidas, justas, movidas;
    std::normal_distribution<> ruido{0, 40};
    for (int i = 0; i < 5000; ++i) {
        salidas.push_back(160.0 * i);
        justas.push_back(160.0 * i + 400);
        movidas.push_back(160.0 * i + 400 + ruido(g));
    }
    assert(fluctuacion(salidas, justas, true) == 0);
    // Media de |D| = sqrt(2/pi) sqrt(2) 40 = 45. Sin valor absoluto, las desviaciones se cancelan.
    assert(std::abs(fluctuacion(salidas, movidas, true) - 45) < 25);
    double media = 0;
    for (std::size_t n = 100; n <= 5000; n += 100) {
        const auto corte = static_cast<std::ptrdiff_t>(n);
        media += fluctuacion({salidas.begin(), salidas.begin() + corte}, {movidas.begin(), movidas.begin() + corte}, false) / 50;
    }
    assert(std::abs(media) < 5);
}

int main() {
    Gen g{2026};
    prueba_udp(g);
    prueba_estados();
    prueba_numeros();
    prueba_flujo(g);
    prueba_ventana_tonta(g);
    prueba_nagle();
    prueba_plazos(g);
    prueba_vuelta();
    prueba_quic(g);
    prueba_rpc(g);
    prueba_rtp(g);
    std::cout << "transporte: todas las comprobaciones superadas\n";
}
