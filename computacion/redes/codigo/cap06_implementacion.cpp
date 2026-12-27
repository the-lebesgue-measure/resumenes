// Capítulo 6: conmutadores por dentro, SDN, multicast, MPLS y movilidad.
// TCAM, malla de conmutación, tablas de flujos con controlador que aprende,
// inundación por camino inverso, árboles de PIM, etiquetas MPLS y Mobile IP.
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <random>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

using Gen = std::mt19937;
int azar(Gen& g, int n) { return static_cast<int>(g() % static_cast<unsigned>(n)); }

// ---------- Memoria direccionable por contenido (TCAM) ----------
// Un bit de máscara a 0 es un comodín. Gana el primer registro que coincide,
// así que los prefijos se guardan de más largo a más corto.
class Tcam {
public:
    struct Registro { std::uint32_t valor{}, mascara{}; int dato{}; };

    static std::uint32_t mascara(int k) { return k == 0 ? 0 : ~std::uint32_t{0} << (32 - k); }

    // Devuelve cuántos registros ha habido que desplazar.
    std::size_t inserta(std::uint32_t prefijo, int k, int dato) {
        const auto pos = std::ranges::find_if(r_, [&](const Registro& r) { return r.mascara < mascara(k); });
        const auto movidos = static_cast<std::size_t>(r_.end() - pos);
        r_.insert(pos, {prefijo & mascara(k), mascara(k), dato});
        return movidos;
    }
    std::optional<int> busca(std::uint32_t clave) const {
        for (const auto& [v, m, d] : r_) if (((clave ^ v) & m) == 0) return d; // en el chip, a la vez
        return std::nullopt;
    }

private:
    std::vector<Registro> r_;
};

// ---------- Malla de barras cruzadas ----------
// Cada entrada tiene una cola; en cada turno, una entrada y una salida solo
// pueden participar en una transferencia. Devuelve los turnos necesarios.
int turnos_malla(std::vector<std::deque<int>> entradas) {
    int turnos = 0;
    while (std::ranges::any_of(entradas, [](const auto& c) { return !c.empty(); })) {
        std::set<int> ocupadas;
        for (auto& cola : entradas)
            if (!cola.empty() && ocupadas.insert(cola.front()).second) cola.pop_front();
        ++turnos;
    }
    return turnos;
}

// ---------- Conmutador OpenFlow ----------
struct Trama { int origen{}, destino{}, puerto{}; };
struct Regla {
    int prioridad{};
    std::optional<int> origen{}, destino{};         // sin valor: comodín
    std::optional<int> salida{};                    // sin valor: no se envía por un puerto concreto
    bool inunda = false, controlador = false, sigue = false;
    mutable int usos = 0;
    bool casa(const Trama& t) const {
        return (!origen || *origen == t.origen) && (!destino || *destino == t.destino);
    }
};
struct Resultado { std::vector<int> puertos; bool avisa = false; };

struct Conmutador {
    int puertos{};
    std::vector<std::vector<Regla>> tablas;

    std::vector<int> todos_salvo(int p) const {
        std::vector<int> v;
        for (int i = 0; i < puertos; ++i) if (i != p) v.push_back(i);
        return v;
    }
    Resultado procesa(const Trama& t) const {
        Resultado res;
        for (const auto& tabla : tablas) {
            const Regla* mejor = nullptr;
            for (const Regla& r : tabla) if (r.casa(t) && (!mejor || r.prioridad > mejor->prioridad)) mejor = &r;
            if (!mejor) break;                      // sin regla: se descarta
            ++mejor->usos;
            if (mejor->salida) res.puertos.push_back(*mejor->salida);
            if (mejor->inunda) res.puertos = todos_salvo(t.puerto);
            res.avisa |= mejor->controlador;
            if (!mejor->sigue) break;
        }
        return res;
    }
    std::size_t reglas() const {
        std::size_t n = 0;
        for (const auto& t : tablas) n += t.size();
        return n;
    }
};

enum class Estrategia { solo_destino, pares, dos_tablas };

// Un controlador que hace de conmutador que aprende. El host h está en el puerto h.
struct RedSdn {
    Estrategia e;
    Conmutador s;
    std::map<int, int> conocidos;                   // host -> puerto, en el controlador
    int avisos = 0, inundaciones = 0;

    RedSdn(int hosts, Estrategia es) : e{es}, s{hosts, {}} {
        if (e == Estrategia::dos_tablas)
            s.tablas = {{{.inunda = true, .sigue = true}}, {{.controlador = true}}};
        else
            s.tablas = {{{.controlador = true}}};
    }
    bool envia(int a, int b) {
        const Trama t{a, b, a};
        Resultado r = s.procesa(t);
        if (r.avisa) {
            ++avisos;
            conocidos[a] = a;
            if (e == Estrategia::dos_tablas) {
                s.tablas[0].push_back({.prioridad = 1, .destino = a, .salida = a, .sigue = true});
                s.tablas[1].push_back({.prioridad = 1, .origen = a});
            } else {
                if (e == Estrategia::solo_destino)
                    s.tablas[0].push_back({.prioridad = 1, .destino = a, .salida = a});
                else if (conocidos.contains(b)) {
                    s.tablas[0].push_back({.prioridad = 1, .origen = a, .destino = b, .salida = b});
                    s.tablas[0].push_back({.prioridad = 1, .origen = b, .destino = a, .salida = a});
                }
                r.puertos = conocidos.contains(b) ? std::vector{b} : s.todos_salvo(a);
            }
        }
        inundaciones += r.puertos.size() > 1;
        return std::ranges::contains(r.puertos, b);
    }
};

// ---------- Grafo con caminos mínimos ----------
class Red {
    std::vector<std::map<int, int>> v_;

public:
    Red(int n, std::initializer_list<std::pair<int, int>> enlaces = {}) : v_(static_cast<std::size_t>(n)) {
        for (const auto& [a, b] : enlaces) une(a, b, 1);
    }
    int size() const { return static_cast<int>(v_.size()); }
    void une(int a, int b, int c) { v_[static_cast<std::size_t>(a)][b] = c; v_[static_cast<std::size_t>(b)][a] = c; }
    const std::map<int, int>& vecinos(int x) const { return v_[static_cast<std::size_t>(x)]; }
    int enlaces() const { int n = 0; for (const auto& m : v_) n += static_cast<int>(m.size()); return n / 2; }

    // Siguiente salto de cada nodo hacia d, y coste. Los costes son simétricos.
    // Solo se usan los enlaces que cumplen la condición.
    using Condicion = std::function<bool(int, int)>;
    struct Rutas { std::vector<int> salto, coste; };
    Rutas hacia(int d, const Condicion& vale = [](int, int) { return true; }) const {
        constexpr int inf = std::numeric_limits<int>::max();
        Rutas r{std::vector<int>(v_.size(), -1), std::vector<int>(v_.size(), inf)};
        std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<>> q;
        r.coste[static_cast<std::size_t>(d)] = 0;
        q.emplace(0, d);
        while (!q.empty()) {
            const auto [c, x] = q.top();
            q.pop();
            if (c > r.coste[static_cast<std::size_t>(x)]) continue;
            for (const auto& [y, w] : vecinos(x)) {
                auto& cy = r.coste[static_cast<std::size_t>(y)];
                if (vale(y, x) && c + w < cy) {
                    cy = c + w;
                    r.salto[static_cast<std::size_t>(y)] = x;
                    q.emplace(cy, y);
                }
            }
        }
        return r;
    }
    std::vector<int> camino(int a, int d, const Condicion& vale = [](int, int) { return true; }) const {
        const Rutas r = hacia(d, vale);
        if (a != d && r.salto[static_cast<std::size_t>(a)] < 0) return {};
        std::vector<int> c{a};
        while (c.back() != d) c.push_back(r.salto[static_cast<std::size_t>(c.back())]);
        return c;
    }
};

Red red_al_azar(Gen& g, int n) {
    Red r{n};
    for (int i = 1; i < n; ++i) r.une(i, azar(g, i), 1 + azar(g, 9));
    for (int i = 0; i < n; ++i) {
        const int a = azar(g, n), b = azar(g, n);
        if (a != b) r.une(a, b, 1 + azar(g, 9));
    }
    return r;
}

// ---------- Multicast ----------
// Dirección Ethernet de un grupo: 01:00:5e y los 23 bits bajos de la dirección IP.
std::uint64_t ethernet_de(std::uint32_t grupo) { return 0x01'00'5e'00'00'00ULL | (grupo & 0x7f'ff'ff); }

// Inundación por camino inverso: solo se acepta lo que llega por el vecino que
// lleva hacia la fuente. Devuelve transmisiones y copias aceptadas por nodo.
struct Inundacion { int transmisiones = 0; std::vector<int> aceptadas; };
Inundacion inunda(const Red& red, int fuente) {
    const auto salto = red.hacia(fuente).salto;
    Inundacion r{0, std::vector<int>(static_cast<std::size_t>(red.size()))};
    std::deque<std::pair<int, int>> q{{-1, fuente}};
    while (!q.empty()) {
        const auto [de, x] = q.front();
        q.pop_front();
        if (de != salto[static_cast<std::size_t>(x)]) continue;
        ++r.aceptadas[static_cast<std::size_t>(x)];
        for (const auto& [y, c] : red.vecinos(x)) if (y != de) { q.emplace_back(x, y); ++r.transmisiones; }
    }
    return r;
}

// Árbol que forman los mensajes Join: cada nodo guarda por dónde entra el
// tráfico del grupo y por qué interfaces debe salir.
struct Arbol {
    int raiz{};
    struct Estado { int entrada = -1; std::set<int> salidas; bool miembro = false; };
    std::map<int, Estado> nodos;

    // Devuelve cuántos enlaces recorre el Join antes de encontrar el árbol.
    int une(const Red& red, int x) {
        nodos[raiz];
        const auto salto = red.hacia(raiz).salto;
        std::vector<int> nuevos;
        for (int y = x; !nodos.contains(y); y = salto[static_cast<std::size_t>(y)]) nuevos.push_back(y);
        for (const int y : nuevos) {
            const int arriba = salto[static_cast<std::size_t>(y)];
            nodos[y].entrada = arriba;
            nodos[arriba].salidas.insert(y);
        }
        nodos[x].miembro = true;
        return static_cast<int>(nuevos.size());
    }
    // Enlaces recorridos hasta cada miembro. Con bidireccional, el paquete sube
    // desde x y baja por las demás ramas; si no, parte siempre de la raíz.
    std::map<int, int> entrega(int x, bool bidireccional) const {
        std::map<int, int> saltos;
        std::deque<std::tuple<int, int, int>> q{{-1, bidireccional ? x : raiz, 0}};
        while (!q.empty()) {
            const auto [de, y, n] = q.front();
            q.pop_front();
            const Estado& e = nodos.at(y);
            if (e.miembro) { assert(!saltos.contains(y)); saltos[y] = n; }
            for (const int z : e.salidas) if (z != de) q.emplace_back(y, z, n + 1);
            if (bidireccional && y != raiz && e.entrada != de) q.emplace_back(y, e.entrada, n + 1);
        }
        return saltos;
    }
};

// ---------- MPLS ----------
struct Lsr {
    struct Entrada { int salida{}; std::optional<int> etiqueta; };  // sin etiqueta: se retira
    std::map<int, Entrada> tabla;                                   // etiqueta de entrada -> acción
    int siguiente = 15;
    int reserva() { return siguiente++; }
};
struct Paquete { std::vector<int> pila; int destino{}; };           // la cima es la última etiqueta

struct RedMpls {
    std::vector<Lsr> r;
    explicit RedMpls(int n) : r(static_cast<std::size_t>(n)) {}
    Lsr& operator[](int i) { return r[static_cast<std::size_t>(i)]; }

    // Instala etiquetas a lo largo de un camino, de la salida a la entrada.
    // Devuelve la que debe poner el primer nodo.
    int instala(const std::vector<int>& camino) {
        const int fin = camino.back();
        int etiqueta = (*this)[fin].reserva();
        (*this)[fin].tabla[etiqueta] = {fin, std::nullopt};
        for (std::size_t i = camino.size() - 1; i-- > 1;) {
            const int propia = (*this)[camino[i]].reserva();
            (*this)[camino[i]].tabla[propia] = {camino[i + 1], etiqueta};
            etiqueta = propia;
        }
        return etiqueta;
    }
    // Sigue el paquete mirando solo la etiqueta de la cima. Para al retirarla.
    std::vector<int> recorre(Paquete& p, int x) {
        std::vector<int> visto;
        while (true) {
            visto.push_back(x);
            const auto [salida, nueva] = (*this)[x].tabla.at(p.pila.back());
            if (!nueva) { p.pila.pop_back(); return visto; }
            p.pila.back() = *nueva;
            x = salida;
        }
    }
};

// ---------- Mobile IP ----------
struct MobileIp {
    struct Vinculo { int agente{}; int caduca{}; };
    const Red& red;
    int agente_local;
    std::optional<int> agente_visitado;             // donde está el móvil; nada: en su red
    std::map<int, Vinculo> cache;                   // corresponsal -> agente visitado
    int reloj = 0;

    int coste(int a, int b) const { return red.hacia(b).coste[static_cast<std::size_t>(a)]; }
    void mueve(std::optional<int> donde) { agente_visitado = donde; }

    // Coste del camino que sigue un paquete del corresponsal al móvil.
    int envia(int corresponsal, bool optimiza) {
        ++reloj;
        int total = 0, desde = corresponsal;
        if (const auto it = cache.find(corresponsal); optimiza && it != cache.end() && it->second.caduca >= reloj) {
            total = coste(corresponsal, it->second.agente);
            if (agente_visitado == it->second.agente) return total;
            desde = it->second.agente;              // ya no está: aviso al origen y vuelta a la red local
            cache.erase(it);
        }
        total += coste(desde, agente_local);
        if (!agente_visitado) return total;
        if (optimiza) cache[corresponsal] = {*agente_visitado, reloj + 10};
        return total + coste(agente_local, *agente_visitado);
    }
};

// ---------- Pruebas ----------
void prueba_rendimiento() {
    // PD, §3.5.1
    assert(40'000'000ULL * 64 * 8 == 20'480'000'000ULL);
    assert(1'333'000'000ULL * 64 == 85'312'000'000ULL);     // el libro dice «algo más de 100 Gbps»
    // D, §3.2.1: cada paquete cruza el bus dos veces.
    assert(5000 / (2 * 100) == 25);
}

void prueba_tcam(Gen& g) {
    Tcam t;                                                  // el patrón 10*1, con 4 bits
    std::uint32_t valor = 0b1001, comodin = 0b1101;
    for (std::uint32_t c = 0; c < 16; ++c) assert((((c ^ valor) & comodin) == 0) == (c == 0b1001 || c == 0b1011));

    std::map<std::pair<int, std::uint32_t>, int> prefijos;
    std::size_t movidos = 0;
    for (int i = 0; i < 400; ++i) {
        const int k = azar(g, 25);
        const std::uint32_t p = static_cast<std::uint32_t>(g() & 0x0f'ff'ff'ff) & Tcam::mascara(k);
        if (!prefijos.emplace(std::pair{k, p}, i).second) continue;
        movidos += t.inserta(p, k, i);
    }
    assert(movidos > 0);
    for (int i = 0; i < 20'000; ++i) {
        const auto d = static_cast<std::uint32_t>(g() & 0x0f'ff'ff'ff);
        std::optional<int> mejor;
        for (const auto& [kp, dato] : prefijos) if ((d & Tcam::mascara(kp.first)) == kp.second) mejor = dato;
        assert(t.busca(d) == mejor);
    }
}

void prueba_malla() {
    assert(turnos_malla({{0}, {2}, {4}, {1}, {3}}) == 1);    // D, fig. 17
    assert(turnos_malla({{0}, {0}, {0}, {0}, {0}}) == 5);
    // El primero de la cola bloquea al segundo, aunque la salida 1 esté libre:
    // hacen falta 3 turnos, cuando con otro orden bastarían 2.
    assert(turnos_malla({{0}, {0, 1}}) == 3 && turnos_malla({{0}, {1, 0}}) == 2);
}

void prueba_openflow(Gen& g) {
    // D, §3.4.2: con reglas por destino, el controlador no llega a conocer a C.
    constexpr int A = 0, B = 1, C = 2;
    for (const Estrategia e : {Estrategia::solo_destino, Estrategia::pares, Estrategia::dos_tablas}) {
        RedSdn r{4, e};
        const auto habla = [&](int a, int b) { const bool ok = r.envia(a, b); assert(ok); };
        habla(B, A); habla(C, B);
        assert(r.conocidos.contains(C) == (e != Estrategia::solo_destino));
    }
    // Todos hablan con todos: n(n-1) reglas con pares y 2n con dos tablas.
    for (const Estrategia e : {Estrategia::pares, Estrategia::dos_tablas}) {
        constexpr int n = 30;
        RedSdn r{n, e};
        const auto ronda = [&] {
            for (int a = 0; a < n; ++a) for (int b = 0; b < n; ++b) if (a != b) { const bool ok = r.envia(a, b); assert(ok); }
        };
        ronda(); ronda();
        const std::size_t defecto = e == Estrategia::pares ? 1 : 2;
        assert(r.s.reglas() - defecto == (e == Estrategia::pares ? n * (n - 1) : 2 * n));
        const int antes = r.avisos;
        for (int i = 0; i < 1000; ++i) { const int a = azar(g, n), b = (a + 1 + azar(g, n - 1)) % n; r.envia(a, b); }
        assert(r.avisos == antes);                           // el controlador ya no interviene
    }
}

// D, §3.4.3.1: S1 y S2 arriba (0 y 1); S3, S4 y S5 abajo (2, 3 y 4).
// Abajo, lo que entra por los servidores sube y lo que llega de arriba baja.
std::vector<int> inunda_tejido(int origen, int maximo) {
    std::vector<int> copias(5);
    std::deque<std::pair<int, int>> q;
    q.emplace_back(origen, 0); q.emplace_back(origen, 1);
    for (int pasos = 0; !q.empty(); ++pasos) {
        assert(pasos < maximo);                              // no hay ciclos
        const auto [de, x] = q.front();
        q.pop_front();
        if (x >= 2) { ++copias[static_cast<std::size_t>(x)]; continue; }
        for (int y = 2; y < 5; ++y) if (y != de) q.emplace_back(x, y);
    }
    return copias;
}
void prueba_tejido() {
    const auto c = inunda_tejido(2, 100);
    assert(c[2] == 0 && c[3] == 2 && c[4] == 2);             // sin ciclos, pero cada destino recibe dos copias
}

void prueba_multicast(Gen& g) {
    std::set<std::uint64_t> direcciones;                     // 32 grupos comparten dirección Ethernet
    for (std::uint32_t alto = 0; alto < 32; ++alto) direcciones.insert(ethernet_de(0xe0'00'01'01 | alto << 23));
    assert(direcciones.size() == 1 && *direcciones.begin() == 0x01'00'5e'00'01'01ULL);

    for (int caso = 0; caso < 300; ++caso) {
        const Red red = red_al_azar(g, 4 + azar(g, 20));
        const int fuente = azar(g, red.size());
        const Inundacion i = inunda(red, fuente);
        assert(std::ranges::all_of(i.aceptadas, [](int n) { return n == 1; }));
        // Cada nodo envía por todos sus enlaces menos por el de llegada.
        assert(i.transmisiones == 2 * red.enlaces() - (red.size() - 1));

        // Árbol de Join: alcanza a todos los miembros usando cada enlace una vez.
        Arbol a{.raiz = fuente, .nodos = {}};
        std::set<int> miembros;
        while (static_cast<int>(miembros.size()) < red.size() / 2) miembros.insert(azar(g, red.size()));
        int joins = 0, unicast = 0;
        for (const int m : miembros) { joins += a.une(red, m); unicast += static_cast<int>(red.camino(m, fuente).size()) - 1; }
        const auto e = a.entrega(fuente, false);
        assert(e.size() == miembros.size());
        assert(joins == static_cast<int>(a.nodos.size()) - 1 && joins <= unicast);
        for (const auto& [m, saltos] : e) assert(saltos == static_cast<int>(red.camino(m, fuente).size()) - 1);
        for (const int m : miembros) {                       // árbol bidireccional
            const auto b = a.entrega(m, true);
            assert(b.size() == miembros.size());
            const int subida = static_cast<int>(red.camino(m, fuente).size()) - 1;
            for (const auto& [x, saltos] : b) assert(saltos <= subida + e.at(x));
        }
    }

    // PD, §4.3.2, figura de PIM-SM: RP = 0; R1 a R5 = 1 a 5.
    const Red red{6, {{1, 3}, {3, 0}, {3, 2}, {0, 2}, {2, 4}, {2, 5}}};
    Arbol comun{.raiz = 0, .nodos = {}}, propio{.raiz = 1, .nodos = {}};
    int pasos = comun.une(red, 4);
    assert(pasos == 2);
    pasos = comun.une(red, 5);
    assert(pasos == 1);                                      // el Join de R5 se queda en R2
    assert((comun.nodos.at(2).salidas == std::set{4, 5} && comun.nodos.at(2).entrada == 0));
    propio.une(red, 4); propio.une(red, 5);
    const int tunel = static_cast<int>(red.camino(1, 0).size()) - 1;
    assert(tunel + comun.entrega(0, false).at(4) == 4 && propio.entrega(1, false).at(4) == 3);
    assert(!propio.nodos.contains(0));                       // el árbol propio no pasa por el RP
}

void prueba_mpls(Gen& g) {
    // PD, §4.4.1: R1 pone 15; R2 cambia 15 por 24; R3 la retira.
    RedMpls m{4};
    m[2].tabla[24] = {2, std::nullopt};
    m[1].tabla[15] = {2, 24};
    Paquete p{{15}, 0};
    assert((m.recorre(p, 1) == std::vector{1, 2} && p.pila.empty()));

    // Con etiquetas repartidas según las tablas IP, el camino no cambia.
    for (int caso = 0; caso < 200; ++caso) {
        const Red red = red_al_azar(g, 4 + azar(g, 12));
        const int d = azar(g, red.size());
        const auto salto = red.hacia(d).salto;
        RedMpls r{red.size()};
        std::vector<int> etiqueta;                           // cada nodo reserva una para el destino d
        for (int x = 0; x < red.size(); ++x) { r[x].siguiente = 16 + azar(g, 1000); etiqueta.push_back(r[x].reserva()); }
        for (int x = 0; x < red.size(); ++x) {
            const int s = salto[static_cast<std::size_t>(x)];
            r[x].tabla[etiqueta[static_cast<std::size_t>(x)]] = x == d ? Lsr::Entrada{d, std::nullopt}
                : Lsr::Entrada{s, etiqueta[static_cast<std::size_t>(s)]};
        }
        for (int x = 0; x < red.size(); ++x) {
            Paquete q{{etiqueta[static_cast<std::size_t>(x)]}, d};
            assert(r.recorre(q, x) == red.camino(x, d));
        }
    }

    // PD, §4.4.2: la red «pez». El mismo destino, dos caminos según el origen.
    const Red pez{8, {{1, 3}, {2, 3}, {3, 6}, {6, 7}, {3, 4}, {4, 5}, {5, 7}}};
    RedMpls r{8};
    Paquete a{{r.instala({1, 3, 6, 7})}, 7}, b{{r.instala({2, 3, 4, 5, 7})}, 7};
    assert((r.recorre(a, 3) == std::vector{3, 6, 7} && r.recorre(b, 3) == std::vector{3, 4, 5, 7}));
    // CSPF: con el enlace 6-7 casi lleno, una demanda de 100 va por abajo.
    std::map<std::pair<int, int>, int> libre{{{6, 7}, 40}};
    const auto cabe = [&](int x, int y) { const auto it = libre.find(std::minmax(x, y)); return it == libre.end() || it->second >= 100; };
    assert((pez.camino(1, 7) == std::vector{1, 3, 6, 7} && pez.camino(1, 7, cabe) == std::vector{1, 3, 4, 5, 7}));

    // PD, §4.4.3: dos circuitos emulados por un solo túnel, con dos etiquetas.
    RedMpls t{4};
    const int tunel = t.instala({0, 1, 2, 3});
    const std::map<int, int> entrada{{101, 7}, {102, 8}}, salida{{7, 202}, {8, 203}};   // VCI -> etiqueta -> VCI
    for (const auto& [vci, circuito] : entrada) {
        Paquete celda{{circuito, tunel}, 0};
        const auto visto = t.recorre(celda, 1);
        assert((visto == std::vector{1, 2, 3} && celda.pila == std::vector{circuito}));
        assert(salida.at(celda.pila.back()) == vci + 101);
    }
}

void prueba_movilidad(Gen& g) {
    // Corresponsal (0) y móvil en la misma red visitada (1); la red local (3), lejos.
    Red red{4};
    red.une(0, 1, 1); red.une(1, 2, 50); red.une(2, 3, 50);
    MobileIp m{red, 3, std::nullopt, {}};
    int c = m.envia(0, true);
    assert(c == 101 && m.cache.empty());                     // en casa: camino normal
    m.mueve(1);
    c = m.envia(0, false);
    assert(c == 201);                                        // triángulo
    c = m.envia(0, true);
    assert(c == 201 && m.cache.at(0).agente == 1);           // el primero avisa al origen
    c = m.envia(0, true);
    assert(c == 1);                                          // los demás, directos
    m.mueve(2);
    c = m.envia(0, true);
    assert(c == 1 + 100 + 50);                               // vínculo anticuado: se corrige
    c = m.envia(0, true);
    assert(c == 51);

    for (int caso = 0; caso < 200; ++caso) {
        const Red r = red_al_azar(g, 5 + azar(g, 10));
        MobileIp x{r, azar(g, r.size()), azar(g, r.size()), {}};
        const int origen = azar(g, r.size());
        const int triangulo = x.envia(origen, true), directo = x.envia(origen, true);
        assert(directo <= triangulo && directo == x.coste(origen, *x.agente_visitado));
    }
}

int main() {
    Gen g{2026};
    prueba_rendimiento();
    prueba_tcam(g);
    prueba_malla();
    prueba_openflow(g);
    prueba_tejido();
    prueba_multicast(g);
    prueba_mpls(g);
    prueba_movilidad(g);
    std::cout << "implementación: todas las comprobaciones superadas\n";
}
