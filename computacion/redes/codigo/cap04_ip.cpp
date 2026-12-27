// Capítulo 4: IP.
// Prefijos y tabla de reenvío, subredes y agregación, cabecera IPv4, fragmentación,
// traceroute, ARP, DHCP, NAT, túneles y direcciones IPv6.
#include <algorithm>
#include <array>
#include <cassert>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <format>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

using Bytes = std::vector<std::uint8_t>;
using IP4 = std::uint32_t;

// ---------- Direcciones y prefijos IPv4 ----------
IP4 ip4(std::string_view texto) {
    IP4 dir = 0;
    unsigned valor = 0, puntos = 0;
    for (const char c : texto) {
        if (c == '.') { dir = dir << 8 | valor; valor = 0; ++puntos; continue; }
        assert(c >= '0' && c <= '9');
        valor = valor * 10 + static_cast<unsigned>(c - '0');
        assert(valor <= 255);
    }
    assert(puntos == 3);
    return dir << 8 | valor;
}
std::string texto(IP4 d) {
    return std::format("{}.{}.{}.{}", d >> 24, d >> 16 & 255, d >> 8 & 255, d & 255);
}

// Desplazar 32 bits un entero de 32 no está definido: /0 se trata aparte.
constexpr IP4 mascara(int k) { return k == 0 ? 0 : ~IP4{0} << (32 - k); }

struct Prefijo {
    IP4 dir{};
    int k{};
    auto operator<=>(const Prefijo&) const = default;
    bool contiene(IP4 d) const { return (d & mascara(k)) == dir; }
    bool contiene(const Prefijo& p) const { return p.k >= k && contiene(p.dir); }
    IP4 ultima() const { return dir | ~mascara(k); }
};
Prefijo prefijo(std::string_view t) {               // "10.3.0.0/16"
    const auto barra = t.find('/');
    const int k = std::stoi(std::string{t.substr(barra + 1)});
    const Prefijo p{ip4(t.substr(0, barra)), k};
    assert((p.dir & ~mascara(k)) == 0);             // los bits de host deben ser 0
    return p;
}

// ---------- Tabla de reenvío: trie binario con el prefijo más largo ----------
class Tabla {
    struct Nodo {
        std::array<std::unique_ptr<Nodo>, 2> hijo;
        std::optional<std::string> salto;
    };
    Nodo raiz_;

public:
    void pon(Prefijo p, std::string salto) {
        Nodo* n = &raiz_;
        for (int i = 0; i < p.k; ++i) {
            auto& h = n->hijo[p.dir >> (31 - i) & 1];
            if (!h) h = std::make_unique<Nodo>();
            n = h.get();
        }
        n->salto = std::move(salto);
    }
    std::optional<std::string> busca(IP4 d) const {
        const Nodo* n = &raiz_;
        std::optional<std::string> mejor = n->salto;
        for (int i = 0; i < 32; ++i) {
            n = n->hijo[d >> (31 - i) & 1].get();
            if (!n) break;
            if (n->salto) mejor = n->salto;         // más profundo: prefijo más largo
        }
        return mejor;
    }
};

// ---------- Subredes y agregación ----------
// Reparte un bloque en subredes de tamaño potencia de 2 con sitio para `hosts`
// más la dirección de red y la de difusión. De mayor a menor no quedan huecos.
std::vector<Prefijo> reparte(Prefijo bloque, std::vector<unsigned> hosts) {
    std::ranges::sort(hosts, std::greater{});
    std::vector<Prefijo> r;
    std::uint64_t libre = bloque.dir;
    for (const unsigned h : hosts) {
        int bits = 2;
        while ((std::uint64_t{1} << bits) < std::uint64_t{h} + 2) ++bits;
        r.push_back({static_cast<IP4>(libre), 32 - bits});
        libre += std::uint64_t{1} << bits;
        assert(libre <= std::uint64_t{bloque.ultima()} + 1);
    }
    return r;
}
// Une parejas de prefijos hermanos y elimina los contenidos en otro.
std::set<Prefijo> agrega(std::set<Prefijo> s) {
    for (int k = 32; k > 0; --k) {
        const auto copia = s;
        for (const Prefijo& p : copia) {
            if (p.k != k) continue;
            const Prefijo padre{p.dir & mascara(k - 1), k - 1};
            const Prefijo hermano{p.dir ^ (IP4{1} << (32 - k)), k};
            if (s.contains(p) && s.contains(hermano)) {
                s.erase(p); s.erase(hermano); s.insert(padre);
            }
        }
    }
    std::erase_if(s, [&s](const Prefijo& p) {
        return std::ranges::any_of(s, [&](const Prefijo& q) { return q != p && q.contiene(p); });
    });
    return s;
}

// ---------- Cabecera IPv4 ----------
std::uint16_t suma_internet(std::span<const std::uint8_t> b) {
    std::uint32_t s = 0;
    for (std::size_t i = 0; i < b.size(); i += 2)
        s += static_cast<std::uint32_t>(b[i] << 8 | (i + 1 < b.size() ? b[i + 1] : 0));
    while (s >> 16) s = (s & 0xffff) + (s >> 16);
    return static_cast<std::uint16_t>(~s);
}
void escribe16(Bytes& b, std::size_t i, std::uint32_t v) {
    b[i] = static_cast<std::uint8_t>(v >> 8);
    b[i + 1] = static_cast<std::uint8_t>(v);
}
std::uint32_t lee16(const Bytes& b, std::size_t i) {
    return static_cast<std::uint32_t>(b[i] << 8 | b[i + 1]);
}
IP4 lee32(const Bytes& b, std::size_t i) { return lee16(b, i) << 16 | lee16(b, i + 2); }

struct Paquete {
    IP4 origen{}, destino{};
    std::uint8_t protocolo{}, ttl{64};
    std::uint16_t ident{};
    bool df{}, mas{};
    std::size_t desplazamiento{};                   // en bytes; en la cabecera va dividido por 8
    Bytes datos;
    bool operator==(const Paquete&) const = default;
};
Bytes serializa(const Paquete& p) {
    assert(p.desplazamiento % 8 == 0 && 20 + p.datos.size() <= 65535);
    Bytes b(20);
    b[0] = 0x45;                                    // versión 4, cabecera de 5 palabras
    escribe16(b, 2, static_cast<std::uint32_t>(20 + p.datos.size()));
    escribe16(b, 4, p.ident);
    escribe16(b, 6, (p.df ? 0x4000U : 0U) | (p.mas ? 0x2000U : 0U)
                        | static_cast<std::uint32_t>(p.desplazamiento / 8));
    b[8] = p.ttl;
    b[9] = p.protocolo;
    escribe16(b, 12, p.origen >> 16);  escribe16(b, 14, p.origen & 0xffff);
    escribe16(b, 16, p.destino >> 16); escribe16(b, 18, p.destino & 0xffff);
    escribe16(b, 10, suma_internet(b));
    b.insert(b.end(), p.datos.begin(), p.datos.end());
    return b;
}
std::optional<Paquete> interpreta(const Bytes& b) {
    if (b.size() < 20 || b[0] >> 4 != 4) return std::nullopt;
    const std::size_t cabecera = (b[0] & 15U) * 4U, total = lee16(b, 2);
    if (cabecera < 20 || total < cabecera || total > b.size()) return std::nullopt;
    if (suma_internet(std::span{b}.first(cabecera)) != 0) return std::nullopt;
    Paquete p;
    p.ident = static_cast<std::uint16_t>(lee16(b, 4));
    p.df = b[6] & 0x40;
    p.mas = b[6] & 0x20;
    p.desplazamiento = (lee16(b, 6) & 0x1fff) * 8;
    p.ttl = b[8];
    p.protocolo = b[9];
    p.origen = lee32(b, 12);
    p.destino = lee32(b, 16);
    // Se usa la longitud total: la trama puede traer relleno.
    p.datos.assign(b.begin() + static_cast<std::ptrdiff_t>(cabecera),
                   b.begin() + static_cast<std::ptrdiff_t>(total));
    return p;
}
// Restar 1 al TTL resta 0x0100 a una palabra; la suma se compensa sin recalcularla.
void baja_ttl(Bytes& b) {
    assert(b[8] > 0);
    --b[8];
    const std::uint32_t s = lee16(b, 10) + 0x0100;
    escribe16(b, 10, (s & 0xffff) + (s >> 16));
}

// ---------- Fragmentación y reensamblado ----------
// Devuelve nada si hace falta fragmentar y el bit DF lo prohíbe.
std::optional<std::vector<Paquete>> fragmenta(const Paquete& p, std::size_t mtu) {
    if (20 + p.datos.size() <= mtu) return std::vector{p};
    if (p.df) return std::nullopt;
    const std::size_t trozo = (mtu - 20) / 8 * 8;
    assert(trozo > 0);
    std::vector<Paquete> r;
    for (std::size_t i = 0; i < p.datos.size(); i += trozo) {
        const std::size_t fin = std::min(i + trozo, p.datos.size());
        Paquete f = p;
        f.desplazamiento = p.desplazamiento + i;
        f.mas = fin < p.datos.size() || p.mas;      // un fragmento intermedio sigue siéndolo
        f.datos.assign(p.datos.begin() + static_cast<std::ptrdiff_t>(i),
                       p.datos.begin() + static_cast<std::ptrdiff_t>(fin));
        r.push_back(std::move(f));
    }
    return r;
}

void junta(std::vector<Paquete>& v, const std::vector<Paquete>& otros) {
    v.insert(v.end(), otros.begin(), otros.end());
}

class Reensamblador {
    using Clave = std::tuple<IP4, IP4, std::uint8_t, std::uint16_t>;
    struct Parcial {
        Bytes datos;
        std::vector<bool> recibido;                 // un bit por bloque de 8 bytes
        std::optional<std::size_t> total;           // se conoce al llegar el último
        int caduca{};
    };
    std::map<Clave, Parcial> parciales_;
    static constexpr int plazo = 30;

public:
    std::optional<Paquete> recibe(const Paquete& f, int ahora) {
        std::erase_if(parciales_, [&](const auto& e) { return e.second.caduca <= ahora; });
        if (!f.mas && f.desplazamiento == 0) return f;          // no está fragmentado
        const Clave clave{f.origen, f.destino, f.protocolo, f.ident};
        auto [it, nuevo] = parciales_.try_emplace(clave);
        Parcial& p = it->second;
        if (nuevo) p.caduca = ahora + plazo;
        const std::size_t fin = f.desplazamiento + f.datos.size();
        if (p.datos.size() < fin) p.datos.resize(fin);
        if (p.recibido.size() < (fin + 7) / 8) p.recibido.resize((fin + 7) / 8);
        std::ranges::copy(f.datos, p.datos.begin() + static_cast<std::ptrdiff_t>(f.desplazamiento));
        for (std::size_t i = f.desplazamiento / 8; i < (fin + 7) / 8; ++i) p.recibido[i] = true;
        if (!f.mas) p.total = fin;
        if (!p.total || std::ranges::contains(p.recibido, false)) return std::nullopt;
        Paquete r = f;
        r.desplazamiento = 0;
        r.mas = false;
        r.datos = std::move(p.datos);
        parciales_.erase(it);
        return r;
    }
    std::size_t pendientes() const { return parciales_.size(); }
};

// ---------- Red de encaminadores, TTL y traceroute ----------
struct Encaminador {
    std::vector<Prefijo> directas;                  // redes de sus interfaces
    Tabla tabla;
};
enum class Aviso { entregado, ttl_agotado, red_inalcanzable };
struct Resultado { Aviso aviso{}; std::string nodo; };

Resultado viaja(const std::map<std::string, Encaminador>& red, std::string nodo, IP4 destino, int ttl) {
    while (true) {
        const Encaminador& r = red.at(nodo);
        if (--ttl == 0) return {Aviso::ttl_agotado, nodo};
        const auto directa = [&](const Prefijo& p) { return p.contiene(destino); };
        if (std::ranges::any_of(r.directas, directa)) return {Aviso::entregado, nodo};
        const auto salto = r.tabla.busca(destino);
        if (!salto) return {Aviso::red_inalcanzable, nodo};
        nodo = *salto;
    }
}
std::vector<std::string> traceroute(const std::map<std::string, Encaminador>& red,
                                    const std::string& primero, IP4 destino) {
    std::vector<std::string> camino;
    for (int ttl = 1; ttl <= 30; ++ttl) {
        const Resultado r = viaja(red, primero, destino, ttl);
        if (r.aviso == Aviso::entregado) return camino;
        camino.push_back(r.nodo);
        if (r.aviso == Aviso::red_inalcanzable) return camino;
    }
    return camino;
}

// ---------- ARP ----------
struct Arp { bool consulta{}; IP4 ip_origen{}; int mac_origen{}; IP4 ip_buscada{}; };

class HostArp {
    IP4 ip_;
    int mac_;
    std::map<IP4, int> cache_;
    std::map<IP4, std::deque<int>> cola_;           // paquetes que esperan respuesta

public:
    std::vector<std::pair<int, int>> enviados;      // (paquete, MAC de destino)
    HostArp(IP4 ip, int mac) : ip_{ip}, mac_{mac} {}

    // Devuelve la consulta que hay que difundir, si hace falta.
    std::optional<Arp> envia(int paquete, IP4 destino) {
        if (const auto it = cache_.find(destino); it != cache_.end()) {
            enviados.emplace_back(paquete, it->second);
            return std::nullopt;
        }
        auto [it, nueva] = cola_.try_emplace(destino);
        it->second.push_back(paquete);
        if (!nueva) return std::nullopt;            // ya hay una consulta en curso
        return Arp{true, ip_, mac_, destino};
    }
    std::optional<Arp> recibe(const Arp& m) {
        const bool para_mi = m.ip_buscada == ip_;
        // Solo se añade al emisor si me busca a mí; si ya estaba, se actualiza.
        if (para_mi || cache_.contains(m.ip_origen)) cache_[m.ip_origen] = m.mac_origen;
        if (const auto it = cola_.find(m.ip_origen); it != cola_.end() && para_mi) {
            for (const int p : it->second) enviados.emplace_back(p, m.mac_origen);
            cola_.erase(it);
        }
        if (para_mi && m.consulta) return Arp{false, ip_, mac_, m.ip_origen};
        return std::nullopt;
    }
    std::optional<int> conoce(IP4 ip) const {
        const auto it = cache_.find(ip);
        return it == cache_.end() ? std::nullopt : std::optional{it->second};
    }
};

// ---------- DHCP: un servidor para varias subredes ----------
class ServidorDhcp {
    struct Concesion { IP4 ip{}; int caduca{}; };
    struct Subred { IP4 primera{}, ultima{}; std::map<std::string, Concesion> concesiones; };
    std::map<Prefijo, Subred> subredes_;
    int duracion_;

public:
    explicit ServidorDhcp(int duracion) : duracion_{duracion} {}
    void rango(Prefijo red, IP4 primera, IP4 ultima) { subredes_[red] = {primera, ultima, {}}; }

    // `red` la añade el agente de retransmisión: es la subred por la que llegó la petición.
    std::optional<IP4> pide(Prefijo red, const std::string& mac, int ahora) {
        Subred& s = subredes_.at(red);
        std::erase_if(s.concesiones, [&](const auto& e) { return e.second.caduca <= ahora; });
        if (const auto it = s.concesiones.find(mac); it != s.concesiones.end()) {
            it->second.caduca = ahora + duracion_;  // renovación
            return it->second.ip;
        }
        std::set<IP4> usadas;
        for (const auto& [m, c] : s.concesiones) usadas.insert(c.ip);
        for (IP4 ip = s.primera; ip <= s.ultima; ++ip)
            if (!usadas.contains(ip)) {
                s.concesiones[mac] = {ip, ahora + duracion_};
                return ip;
            }
        return std::nullopt;
    }
};

// ---------- NAT ----------
struct Socket { std::string host; int puerto{}; auto operator<=>(const Socket&) const = default; };

class Nat {
    std::map<std::pair<Socket, int>, Socket> tabla_;    // (remoto, puerto externo) -> interno

public:
    int sale(const Socket& interno, const Socket& remoto) {
        for (const auto& [clave, valor] : tabla_)
            if (clave.first == remoto && valor == interno) return clave.second;
        int puerto = interno.puerto;                // solo se cambia si hay conflicto
        while (tabla_.contains({remoto, puerto})) ++puerto;
        tabla_[{remoto, puerto}] = interno;
        return puerto;
    }
    std::optional<Socket> entra(const Socket& remoto, int puerto_externo) const {
        const auto it = tabla_.find({remoto, puerto_externo});
        return it == tabla_.end() ? std::nullopt : std::optional{it->second};
    }
    std::size_t filas() const { return tabla_.size(); }
};

// ---------- Túnel IP en IP ----------
Paquete encapsula(const Paquete& interior, IP4 entrada, IP4 salida) {
    return {.origen = entrada, .destino = salida, .protocolo = 4, .datos = serializa(interior)};
}
std::optional<Paquete> desencapsula(const Paquete& exterior) {
    return exterior.protocolo == 4 ? interpreta(exterior.datos) : std::nullopt;
}

// ---------- IPv6 ----------
using IP6 = std::array<std::uint16_t, 8>;

IP6 ip6(std::string_view t) {
    std::vector<std::uint16_t> antes, despues;
    bool hueco = false;
    if (t.starts_with("::")) { hueco = true; t.remove_prefix(2); }
    while (!t.empty()) {
        const auto fin = std::min(t.find(':'), t.size());
        const std::string_view grupo = t.substr(0, fin);
        auto& lista = hueco ? despues : antes;
        if (grupo.contains('.')) {                  // IPv4 incrustada al final
            const IP4 d = ip4(grupo);
            lista.push_back(static_cast<std::uint16_t>(d >> 16));
            lista.push_back(static_cast<std::uint16_t>(d));
        } else {
            lista.push_back(static_cast<std::uint16_t>(std::stoul(std::string{grupo}, nullptr, 16)));
        }
        t.remove_prefix(fin);
        if (t.starts_with("::")) { assert(!hueco); hueco = true; t.remove_prefix(2); }
        else if (!t.empty()) t.remove_prefix(1);
    }
    assert(hueco ? antes.size() + despues.size() < 8 : antes.size() == 8);
    IP6 r{};
    std::ranges::copy(antes, r.begin());
    std::ranges::copy_backward(despues, r.end());
    return r;
}
// Forma recomendada (RFC 5952): minúsculas, sin ceros a la izquierda, y "::" en
// la primera de las series más largas de dos o más grupos nulos.
std::string texto(const IP6& d) {
    std::size_t mejor = 8, largo = 1;
    for (std::size_t i = 0; i < 8; ++i) {
        std::size_t j = i;
        while (j < 8 && d[j] == 0) ++j;
        if (j - i > largo) { mejor = i; largo = j - i; }
        if (j > i) i = j - 1;
    }
    std::string s;
    for (std::size_t i = 0; i < 8; ++i) {
        if (i == mejor) { s += "::"; i += largo - 1; continue; }
        if (!s.empty() && s.back() != ':') s += ':';
        s += std::format("{:x}", d[i]);
    }
    return s;
}

using MAC = std::array<std::uint8_t, 6>;
// Identificador EUI-64 modificado: fffe en el centro e inversión del séptimo bit.
IP6 con_eui64(IP6 red, const MAC& m) {
    red[4] = static_cast<std::uint16_t>((m[0] ^ 2) << 8 | m[1]);
    red[5] = static_cast<std::uint16_t>(m[2] << 8 | 0xff);
    red[6] = static_cast<std::uint16_t>(0xfe00 | m[3]);
    red[7] = static_cast<std::uint16_t>(m[4] << 8 | m[5]);
    return red;
}
IP6 nodo_solicitado(const IP6& d) {                 // ff02::1:ff más los 3 últimos bytes
    IP6 r = ip6("ff02::1:ff00:0");
    r[6] |= d[6] & 0xff;
    r[7] = d[7];
    return r;
}
MAC mac_multicast(const IP6& d) {
    return {0x33, 0x33, static_cast<std::uint8_t>(d[6] >> 8), static_cast<std::uint8_t>(d[6]),
            static_cast<std::uint8_t>(d[7] >> 8), static_cast<std::uint8_t>(d[7])};
}
IP6 sintetica_nat64(IP6 prefijo96, IP4 d) {
    prefijo96[6] = static_cast<std::uint16_t>(d >> 16);
    prefijo96[7] = static_cast<std::uint16_t>(d);
    return prefijo96;
}
IP6 prefijo_6to4(IP4 d) {
    return {0x2002, static_cast<std::uint16_t>(d >> 16), static_cast<std::uint16_t>(d)};
}

// ---------- Pruebas ----------
void prueba_reenvio(std::mt19937& gen) {
    // D, §9.5
    Tabla t;
    for (const auto& [p, s] : {std::pair{"10.3.0.0/16", "A"}, {"10.4.1.0/24", "B"}, {"10.4.2.0/24", "C"},
                               {"10.4.3.0/24", "D"}, {"10.3.37.0/24", "E"}}) t.pon(prefijo(p), s);
    assert(t.busca(ip4("10.3.67.101")) == "A" && t.busca(ip4("10.3.59.131")) == "A");
    assert(t.busca(ip4("10.4.1.101")) == "B" && t.busca(ip4("10.4.3.233")) == "D");
    assert(t.busca(ip4("10.3.37.103")) == "E" && !t.busca(ip4("8.8.8.8")));
    t.pon(prefijo("0.0.0.0/0"), "ISP");             // ruta por omisión
    assert(t.busca(ip4("8.8.8.8")) == "ISP" && t.busca(ip4("10.3.37.103")) == "E");

    // PD, §3.3.5: la tabla de R1
    Tabla r1;
    r1.pon(prefijo("128.96.34.0/25"), "interfaz 0");
    r1.pon(prefijo("128.96.34.128/25"), "interfaz 1");
    r1.pon(prefijo("128.96.33.0/24"), "R2");
    assert((ip4("128.96.34.15") & mascara(25)) == ip4("128.96.34.0"));
    assert(r1.busca(ip4("128.96.34.139")) == "interfaz 1" && r1.busca(ip4("128.96.33.14")) == "R2");

    // El trie coincide con la búsqueda lineal en tablas al azar.
    for (int caso = 0; caso < 200; ++caso) {
        Tabla trie;
        std::map<Prefijo, std::string> lista;
        for (int i = 0; i < 60; ++i) {
            const int k = static_cast<int>(gen() % 33);
            const Prefijo p{static_cast<IP4>(gen()) & 0xff00ff0f & mascara(k), k};
            lista[p] = std::to_string(i);
            trie.pon(p, std::to_string(i));
        }
        for (int i = 0; i < 300; ++i) {
            const IP4 d = static_cast<IP4>(gen()) & 0xff00ff0f;
            std::optional<std::string> esperado;
            int k = -1;
            for (const auto& [p, s] : lista) if (p.contiene(d) && p.k > k) { k = p.k; esperado = s; }
            assert(trie.busca(d) == esperado);
        }
    }
}

void prueba_subredes(std::mt19937& gen) {
    // D, §9.6.1: 70, 40, 25 y 20 hosts en un /24. El libro coloca A en 128-255.
    const auto s = reparte(prefijo("200.0.0.0/24"), {70, 40, 25, 20});
    assert((s == std::vector{prefijo("200.0.0.0/25"), prefijo("200.0.0.128/26"),
                             prefijo("200.0.0.192/27"), prefijo("200.0.0.224/27")}));
    const std::array libro{prefijo("200.0.0.128/25"), prefijo("200.0.0.0/26"),
                           prefijo("200.0.0.64/27"), prefijo("200.0.0.96/27")};
    for (const Prefijo& a : libro)
        for (const Prefijo& b : libro) assert(a == b || (!a.contiene(b) && !b.contiene(a)));
    assert(agrega({libro.begin(), libro.end()}) == std::set{prefijo("200.0.0.0/24")});

    // D, §9.6: el tercer byte de 147.126.16.0/20 va de 16 a 31, no de 32 a 63.
    const Prefijo p = prefijo("147.126.16.0/20");
    assert(p.dir == ip4("147.126.16.0") && p.ultima() == ip4("147.126.31.255"));

    // PD, §3.3.5: 16 redes de clase C contiguas forman un /20.
    std::set<Prefijo> c;
    for (IP4 i = 16; i < 32; ++i) c.insert({ip4("192.4.0.0") | i << 8, 24});
    assert(agrega(c) == std::set{prefijo("192.4.16.0/20")});
    // Ocho seguidas pero mal alineadas no caben en un solo prefijo.
    c.clear();
    for (IP4 i = 20; i < 28; ++i) c.insert({ip4("192.4.0.0") | i << 8, 24});
    assert((agrega(c) == std::set{prefijo("192.4.20.0/22"), prefijo("192.4.24.0/22")}));

    // Agregar conserva exactamente las mismas direcciones.
    for (int caso = 0; caso < 100; ++caso) {
        std::set<Prefijo> antes;
        for (int i = 0; i < 40; ++i) {
            const int k = 24 + static_cast<int>(gen() % 9);
            antes.insert({(ip4("10.0.0.0") | static_cast<IP4>(gen() & 0x3ff)) & mascara(k), k});
        }
        const auto despues = agrega(antes);
        assert(despues.size() <= antes.size());
        const auto cubre = [](const std::set<Prefijo>& q, IP4 d) {
            return std::ranges::any_of(q, [d](const Prefijo& x) { return x.contiene(d); });
        };
        for (IP4 d = ip4("10.0.0.0"); d < ip4("10.0.4.0"); ++d) assert(cubre(antes, d) == cubre(despues, d));
    }
}

Bytes al_azar(std::size_t n, std::mt19937& gen) {
    Bytes b(n);
    for (auto& x : b) x = static_cast<std::uint8_t>(gen());
    return b;
}

void prueba_cabecera(std::mt19937& gen) {
    for (int caso = 0; caso < 2000; ++caso) {
        const Paquete p{.origen = static_cast<IP4>(gen()), .destino = static_cast<IP4>(gen()), .protocolo = 6,
                        .ttl = 64, .ident = static_cast<std::uint16_t>(gen()), .datos = al_azar(gen() % 40, gen)};
        Bytes b = serializa(p);
        assert(b[0] == 0x45 && interpreta(b) == p);
        for (int salto = 1; salto <= 63; ++salto) {     // la suma sigue siendo válida en cada salto
            baja_ttl(b);
            const auto q = interpreta(b);
            assert(q && q->ttl == 64 - salto);
        }
        Bytes rota = b;                                 // se detecta un bit dañado
        rota[gen() % 20] ^= static_cast<std::uint8_t>(1U << gen() % 8);
        assert(!interpreta(rota));
    }
    // Un ACK de TCP (40 bytes) viaja en una trama rellenada hasta 46: se usa la longitud total.
    Bytes corta = serializa({.origen = 1, .destino = 2, .protocolo = 6, .datos = Bytes(20, 7)});
    corta.resize(46);
    assert(interpreta(corta)->datos.size() == 20);
}

void prueba_fragmentos(std::mt19937& gen) {
    using Lista = std::vector<std::tuple<std::size_t, std::size_t, bool>>;
    const auto resume = [](const std::vector<Paquete>& v) {
        Lista r;
        for (const Paquete& f : v) r.emplace_back(f.desplazamiento, f.datos.size(), f.mas);
        return r;
    };
    // PD, §3.3.2: 1400 bytes de datos y una MTU de 532.
    Paquete p{.origen = 5, .destino = 8, .protocolo = 17, .ident = 77, .datos = al_azar(1400, gen)};
    const auto pd = fragmenta(p, 532).value();
    assert((resume(pd) == Lista{{0, 512, true}, {512, 512, true}, {1024, 376, false}}));
    assert(lee16(serializa(pd[1]), 6) == (0x2000 | 64) && lee16(serializa(pd[2]), 6) == 128);

    // D, §9.4: 1480 bytes; primero MTU 1000 y después 400.
    p.datos = al_azar(1480, gen);
    const auto primero = fragmenta(p, 1000).value();
    assert((resume(primero) == Lista{{0, 976, true}, {976, 504, false}}));
    std::vector<Paquete> todos;
    for (const Paquete& f : primero) junta(todos, fragmenta(f, 400).value());
    assert((resume(todos) == Lista{{0, 376, true}, {376, 376, true}, {752, 224, true},
                                   {976, 376, true}, {1352, 128, false}}));
    assert(fragmenta(p, 400)->size() == 4);             // de una vez bastan cuatro

    p.df = true;
    assert(!fragmenta(p, 1000) && fragmenta(p, 1500)->size() == 1);
    p.df = false;

    // Paquetes mezclados, desordenados, duplicados y fragmentados varias veces.
    Reensamblador r;
    for (int caso = 0; caso < 300; ++caso) {
        std::vector<Paquete> originales, cola;
        for (std::uint16_t i = 0; i < 3; ++i) {
            Paquete q = p;
            q.ident = i;
            q.datos = al_azar(1 + gen() % 4000, gen);
            originales.push_back(q);
            cola.push_back(q);
        }
        for (int salto = 0; salto < 3; ++salto) {
            std::vector<Paquete> nueva;
            for (const Paquete& f : cola) junta(nueva, fragmenta(f, 68 + gen() % 1500).value());
            cola = std::move(nueva);
        }
        std::ranges::shuffle(cola, gen);
        std::size_t completos = 0;
        for (const Paquete& f : cola)
            if (const auto q = r.recibe(f, caso)) { assert(*q == originales[q->ident]); ++completos; }
        assert(completos == 3 && r.pendientes() == 0);
    }
    // Si se pierde un fragmento, los demás ocupan memoria hasta que vence el plazo.
    assert(!r.recibe(pd[0], 1000) && !r.recibe(pd[2], 1001) && r.pendientes() == 1);
    assert(!r.recibe(pd[1], 1030) && r.pendientes() == 1);  // llega tarde: empieza de nuevo
}

void prueba_camino() {
    // D, §1.10.1: 200.0.0/24 -- R1 -- R2 -- R3 -- 200.0.1/24
    std::map<std::string, Encaminador> red;
    const Prefijo izq = prefijo("200.0.0.0/24"), der = prefijo("200.0.1.0/24");
    red["R1"].directas = {izq}; red["R1"].tabla.pon(der, "R2");
    red["R2"].tabla.pon(izq, "R1"); red["R2"].tabla.pon(der, "R3");
    red["R3"].directas = {der}; red["R3"].tabla.pon(izq, "R2");
    const IP4 d = ip4("200.0.1.37");
    assert(viaja(red, "R1", d, 64).aviso == Aviso::entregado);
    assert((traceroute(red, "R1", d) == std::vector<std::string>{"R1", "R2", "R3"}));
    assert(viaja(red, "R1", ip4("9.9.9.9"), 64).aviso == Aviso::red_inalcanzable);

    // Un ciclo de rutas por omisión: el TTL retira el paquete.
    red["R1"].tabla.pon(prefijo("0.0.0.0/0"), "R2");
    red["R2"].tabla.pon(prefijo("0.0.0.0/0"), "R1");
    assert(viaja(red, "R1", ip4("9.9.9.9"), 64).aviso == Aviso::ttl_agotado);
}

void prueba_arp() {
    const IP4 a = ip4("10.0.0.1"), b = ip4("10.0.0.2"), c = ip4("10.0.0.3");
    HostArp A{a, 0xA}, B{b, 0xB}, C{c, 0xC};
    // 22 fragmentos seguidos provocan una sola consulta.
    std::optional<Arp> consulta;
    int consultas = 0;
    for (int i = 0; i < 22; ++i)
        if (const auto q = A.envia(i, b)) { consulta = q; ++consultas; }
    assert(consultas == 1 && A.enviados.empty());
    assert(!C.recibe(*consulta) && !C.conoce(a));       // C no es el destino: no lo anota
    const auto respuesta = B.recibe(*consulta);
    assert(respuesta && B.conoce(a) == 0xA);            // B prevé que tendrá que contestar
    assert(!A.recibe(*respuesta) && A.enviados.size() == 22 && A.enviados.back().second == 0xB);
    assert(!A.envia(22, b));                            // ya está en la caché

    // Suplantación y relevo usan el mismo mecanismo: otra MAC anuncia la IP de B.
    const Arp gratuito{true, b, 0xBAD, b};
    A.recibe(gratuito);
    C.recibe(gratuito);
    assert(A.conoce(b) == 0xBAD && !C.conoce(b));
}

void prueba_dhcp() {
    ServidorDhcp s{100};
    const Prefijo r1 = prefijo("10.0.1.0/24"), r2 = prefijo("10.0.2.0/24");
    s.rango(r1, ip4("10.0.1.10"), ip4("10.0.1.11"));
    s.rango(r2, ip4("10.0.2.10"), ip4("10.0.2.20"));
    assert(s.pide(r1, "aa", 0) == ip4("10.0.1.10") && s.pide(r1, "bb", 0) == ip4("10.0.1.11"));
    assert(!s.pide(r1, "cc", 50));                      // rango agotado
    assert(s.pide(r1, "aa", 90) == ip4("10.0.1.10"));   // aa renueva; bb se apagó
    assert(s.pide(r1, "cc", 100) == ip4("10.0.1.11"));  // se reutiliza la de bb
    assert(s.pide(r2, "aa", 100) == ip4("10.0.2.10"));  // la subred decide la dirección
}

void prueba_nat() {
    // D, §9.7: las dos tablas del libro.
    Nat n;
    const Socket S{"S", 80}, T{"T", 80}, A{"A", 3000}, B{"B", 3000};
    assert(n.sale(A, S) == 3000 && n.sale(B, T) == 3000);
    assert(n.entra(S, 3000) == A && n.entra(T, 3000) == B);
    assert(n.sale(B, S) == 3001 && n.entra(S, 3001) == B && n.filas() == 3);
    assert(n.sale(A, S) == 3000 && n.filas() == 3);     // misma conexión, misma fila
    assert(!n.entra({"X", 80}, 3000));                  // nadie de fuera puede empezar
    // D, §9.7.1: TFTP responde desde otro puerto y la respuesta se pierde.
    const int p = n.sale({"A", 4000}, {"C", 69});
    assert(n.entra({"C", 69}, p) && !n.entra({"C", 3000}, p));
    // D, §9.7.3: atravesar dos NAT cuando ambos lados envían.
    Nat na, nb;
    const Socket ha{"a", 2222}, hb{"b", 2222}, pa{"NA", 2222}, pb{"NB", 2222};
    nb.sale(hb, pa);
    assert(!na.entra(pb, 2222));                        // los primeros paquetes de B se descartan
    na.sale(ha, pb);
    assert(na.entra(pb, 2222) == ha && nb.entra(pa, 2222) == hb);
}

void prueba_tunel(std::mt19937& gen) {
    // PD, §3.3.9: R1 envía a la red 2 por un túnel hasta R2 = 18.5.0.1.
    Tabla r1;
    r1.pon(prefijo("1.0.0.0/8"), "interfaz 0");
    r1.pon(prefijo("2.0.0.0/8"), "virtual 0");
    r1.pon(prefijo("0.0.0.0/0"), "interfaz 1");
    const Paquete interior{.origen = ip4("1.0.0.7"), .destino = ip4("2.0.0.9"), .protocolo = 6,
                           .datos = al_azar(1000, gen)};
    assert(r1.busca(interior.destino) == "virtual 0");
    const Paquete exterior = encapsula(interior, ip4("9.9.9.1"), ip4("18.5.0.1"));
    assert(r1.busca(exterior.destino) == "interfaz 1");
    assert(serializa(exterior).size() == serializa(interior).size() + 20);
    assert(desencapsula(exterior) == interior);
}

void prueba_ipv6(std::mt19937& gen) {
    assert(texto(ip6("47CD:0000:0000:0000:0000:0000:A456:0124")) == "47cd::a456:124");
    assert(texto(ip6("::1")) == "::1" && texto(IP6{}) == "::" && texto(ip6("ff02::1")) == "ff02::1");
    assert(ip6("::FFFF:128.96.33.81") == ip6("::ffff:8060:2151"));
    assert(texto(ip6("2001:0:0:1::")) == "2001:0:0:1::" && texto(ip6("1:0:2:3:4:5:6:7")) == "1:0:2:3:4:5:6:7");
    for (int i = 0; i < 20000; ++i) {
        IP6 d{};
        for (auto& g : d) if (gen() % 2) g = static_cast<std::uint16_t>(gen() >> gen() % 16);
        assert(ip6(texto(d)) == d);
    }
    // D, §11.2.1 y §11.2.2
    const MAC m{0x00, 0xa0, 0xcc, 0x24, 0xb0, 0xe4};
    const IP6 local = con_eui64(ip6("fe80::"), m);
    assert(texto(local) == "fe80::2a0:ccff:fe24:b0e4");
    // D, §11.4 y §11.6.3
    assert(texto(nodo_solicitado(local)) == "ff02::1:ff24:b0e4");
    assert((mac_multicast(ip6("ff02::1")) == MAC{0x33, 0x33, 0, 0, 0, 1}));
    // D, §12.6 y §12.7
    assert(texto(prefijo_6to4(ip4("129.3.5.7"))) == "2002:8103:507::");
    assert(sintetica_nat64(ip6("2000:cafe::"), ip4("162.216.18.28")) == ip6("2000:cafe::a2d8:121c"));
}

int main() {
    std::mt19937 gen{2026};
    assert(texto(ip4("171.69.210.245")) == "171.69.210.245");
    prueba_reenvio(gen);
    prueba_subredes(gen);
    prueba_cabecera(gen);
    prueba_fragmentos(gen);
    prueba_camino();
    prueba_arp();
    prueba_dhcp();
    prueba_nat();
    prueba_tunel(gen);
    prueba_ipv6(gen);
    std::cout << "ip: todas las comprobaciones superadas\n";
}
