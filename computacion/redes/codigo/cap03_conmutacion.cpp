// Capítulo 3: conmutación y Ethernet conmutada.
// Circuitos virtuales con señalización, encaminamiento desde el origen,
// conmutadores que aprenden, árbol de expansión distribuido y etiquetas VLAN.
#include <algorithm>
#include <cassert>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <optional>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

// ---------- Circuitos virtuales ----------
struct Extremo {                                    // interfaz y VCI en un enlace
    int interfaz{}, vci{};
    auto operator<=>(const Extremo&) const = default;
};
using TablaVC = std::map<Extremo, Extremo>;         // (entrada, VCI) -> (salida, VCI)

struct Salto { std::string conmutador; int entrada{}, salida{}; };
using RedVC = std::map<std::string, TablaVC>;

int vci_libre(const TablaVC& tabla, int interfaz) {
    int v = 0;
    while (tabla.contains({interfaz, v})) ++v;
    return v;
}

// El mensaje de establecimiento avanza reservando el VCI de entrada en cada
// conmutador; la confirmación vuelve comunicando a cada nodo el VCI del siguiente.
// `preferidos` fija los VCI de entrada (para reproducir los del libro).
int establece(RedVC& red, const std::vector<Salto>& ruta, int vci_destino,
              const std::vector<int>& preferidos = {}) {
    std::vector<int> elegidos;
    for (std::size_t i = 0; i < ruta.size(); ++i) {
        TablaVC& t = red[ruta[i].conmutador];
        const int v = preferidos.empty() ? vci_libre(t, ruta[i].entrada) : preferidos[i];
        const bool nuevo = t.emplace(Extremo{ruta[i].entrada, v}, Extremo{ruta[i].salida, -1}).second;
        assert(nuevo);
        elegidos.push_back(v);
    }
    int siguiente = vci_destino;                    // lo elige el destino
    for (std::size_t i = ruta.size(); i-- > 0;) {
        red[ruta[i].conmutador][{ruta[i].entrada, elegidos[i]}].vci = siguiente;
        siguiente = elegidos[i];
    }
    return siguiente;                               // el VCI que debe usar el origen
}

// Un paquete recorre la ruta; devuelve el VCI con que llega, o nada si se descarta.
std::optional<int> envia(const RedVC& red, const std::vector<Salto>& ruta, int vci) {
    for (const Salto& s : ruta) {
        const auto r = red.find(s.conmutador);
        if (r == red.end()) return std::nullopt;
        const auto e = r->second.find({s.entrada, vci});
        if (e == r->second.end() || e->second.interfaz != s.salida) return std::nullopt;
        vci = e->second.vci;
    }
    return vci;
}
void libera(RedVC& red, const std::vector<Salto>& ruta, int vci) {
    for (const Salto& s : ruta) {
        TablaVC& t = red[s.conmutador];
        const auto e = t.find({s.entrada, vci});
        if (e == t.end()) return;
        vci = e->second.vci;
        t.erase(e);
    }
}

// ---------- Encaminamiento desde el origen (se lee el elemento de la derecha) ----------
int rota(std::vector<int>& cabecera) {
    const int puerto = cabecera.back();
    std::rotate(cabecera.begin(), cabecera.end() - 1, cabecera.end());
    return puerto;
}
int recorta(std::vector<int>& cabecera) {
    const int puerto = cabecera.back();
    cabecera.pop_back();
    return puerto;
}
int avanza(const std::vector<int>& cabecera, std::size_t& puntero) { return cabecera[--puntero]; }

// ---------- Conmutador que aprende ----------
using Mac = std::string;
const Mac kBroadcast = "*";

class Conmutador {
public:
    static constexpr int kTtl = 120;                // segundos
    explicit Conmutador(int puertos, std::size_t capacidad = 1024)
        : puertos_{puertos}, capacidad_{capacidad} {}

    // Aprende el origen y devuelve los puertos por los que reenvía.
    std::vector<int> recibe(const Mac& origen, const Mac& destino, int entrada, int ahora) {
        caduca(ahora);
        if (tabla_.contains(origen) || tabla_.size() < capacidad_) tabla_[origen] = {entrada, ahora + kTtl};
        const auto e = tabla_.find(destino);
        if (destino != kBroadcast && e != tabla_.end())
            return e->second.puerto == entrada ? std::vector<int>{} : std::vector<int>{e->second.puerto};
        std::vector<int> salida;                    // desconocido o broadcast: inundación
        for (int p = 0; p < puertos_; ++p)
            if (p != entrada) salida.push_back(p);
        return salida;
    }
    bool conoce(const Mac& m) const { return tabla_.contains(m); }

private:
    struct Entrada { int puerto{}, vence{}; };
    void caduca(int ahora) {
        std::erase_if(tabla_, [ahora](const auto& par) { return par.second.vence <= ahora; });
    }
    int puertos_;
    std::size_t capacidad_;
    std::map<Mac, Entrada> tabla_;
};

// ---------- Árbol de expansión ----------
using Enlace = std::pair<int, int>;                 // identificadores ordenados
Enlace enlace(int a, int b) { return {std::min(a, b), std::max(a, b)}; }

struct Mensaje {                                    // el orden lexicográfico es "mejor que"
    int raiz{}, distancia{}, emisor{};
    auto operator<=>(const Mensaje&) const = default;
};

class RedConmutada {
public:
    explicit RedConmutada(const std::set<Enlace>& enlaces) {
        for (auto [a, b] : enlaces) { vecinos_[a].insert(b); vecinos_[b].insert(a); }
        reinicia();
    }
    void falla(int conmutador) {                    // los demás vuelven a proclamarse raíz
        for (int v : vecinos_.at(conmutador)) vecinos_[v].erase(conmutador);
        vecinos_.erase(conmutador);
        reinicia();
    }
    // Rondas de mensajes hasta que nada cambia; cada nodo solo usa lo que oye.
    int converge() {
        for (int rondas = 1;; ++rondas) {
            std::map<int, std::vector<Mensaje>> buzon;
            for (const auto& [id, vs] : vecinos_)
                for (int v : vs) buzon[v].push_back({estado_[id].raiz, estado_[id].distancia, id});
            bool cambia = false;
            for (auto& [id, mensajes] : buzon) {
                const Mensaje mejor = *std::ranges::min_element(mensajes);
                Estado nuevo{id, 0, id};
                if (mejor.raiz < id) nuevo = {mejor.raiz, mejor.distancia + 1, mejor.emisor};
                if (nuevo != estado_[id]) { estado_[id] = nuevo; cambia = true; }
            }
            if (!cambia) return rondas;
        }
    }
    int raiz(int id) const { return estado_.at(id).raiz; }
    int padre(int id) const { return estado_.at(id).padre; }
    int distancia(int id) const { return estado_.at(id).distancia; }
    // Conmutador designado de un enlace: el mejor mensaje de sus dos extremos.
    int designado(int a, int b) const {
        const Mensaje ma{raiz(a), distancia(a), a}, mb{raiz(b), distancia(b), b};
        return ma < mb ? a : b;
    }
    // Un enlace queda activo si su extremo no designado llega por él a la raíz.
    std::set<Enlace> activos() const {
        std::set<Enlace> s;
        for (auto [a, b] : todos()) {
            const int d = designado(a, b), otro = d == a ? b : a;
            if (padre(otro) == d) s.insert({a, b});
        }
        return s;
    }
    std::set<Enlace> todos() const {
        std::set<Enlace> s;
        for (const auto& [id, vs] : vecinos_)
            for (int v : vs) s.insert(enlace(id, v));
        return s;
    }
    std::size_t nodos() const { return vecinos_.size(); }

private:
    struct Estado { int raiz{}, distancia{}, padre{}; bool operator==(const Estado&) const = default; };
    void reinicia() {
        estado_.clear();
        for (const auto& par : vecinos_) estado_[par.first] = {par.first, 0, par.first};
    }
    std::map<int, std::set<int>> vecinos_;
    std::map<int, Estado> estado_;
};

std::map<int, int> distancias(const std::set<Enlace>& enlaces, int origen) {
    std::map<int, int> d{{origen, 0}};
    std::queue<int> cola{{origen}};
    while (!cola.empty()) {
        const int u = cola.front();
        cola.pop();
        for (auto [a, b] : enlaces) {
            if (a != u && b != u) continue;
            const int v = a == u ? b : a;
            if (d.emplace(v, d[u] + 1).second) cola.push(v);
        }
    }
    return d;
}

// Inunda desde un conmutador; devuelve las copias en tránsito en cada ronda.
std::vector<int> inunda(const std::set<Enlace>& enlaces, int origen, int rondas) {
    std::vector<std::pair<int, int>> en_transito{{0, origen}};       // (viene de, está en)
    std::vector<int> copias;
    for (int r = 0; r < rondas; ++r) {
        std::vector<std::pair<int, int>> siguiente;
        for (auto [de, en] : en_transito)
            for (auto [a, b] : enlaces) {
                if (a != en && b != en) continue;
                const int v = a == en ? b : a;
                if (v != de) siguiente.emplace_back(en, v);
            }
        en_transito = std::move(siguiente);
        copias.push_back(static_cast<int>(en_transito.size()));
    }
    return copias;
}

// ---------- VLAN 802.1Q ----------
using Bytes = std::vector<std::uint8_t>;
Bytes etiqueta(Bytes trama, unsigned vid, unsigned prioridad = 0) {
    assert(vid < 4096 && prioridad < 8 && trama.size() >= 14);
    const unsigned tci = prioridad << 13U | vid;
    const Bytes campo{0x81, 0x00, static_cast<std::uint8_t>(tci >> 8U), static_cast<std::uint8_t>(tci & 0xFFU)};
    trama.insert(trama.begin() + 12, campo.begin(), campo.end());    // tras las dos direcciones
    return trama;
}
std::optional<unsigned> vid(const Bytes& t) {
    if (t.size() < 18 || t[12] != 0x81 || t[13] != 0x00) return std::nullopt;
    return (static_cast<unsigned>(t[14]) << 8U | t[15]) & 0x0FFFU;
}
Bytes quita_etiqueta(Bytes t) {
    if (vid(t)) t.erase(t.begin() + 12, t.begin() + 16);
    return t;
}

// ---------- Comprobaciones ----------
void prueba_circuitos() {
    // PD, §3.1.2: A -> S1 -> S2 -> S3 -> B con VCI 5, 11, 7 y 4.
    const std::vector<Salto> ruta{{"S1", 2, 1}, {"S2", 3, 2}, {"S3", 0, 1}};
    RedVC red;
    assert(establece(red, ruta, 4, {5, 11, 7}) == 5);
    assert((red["S1"] == TablaVC{{{2, 5}, {1, 11}}}));
    assert((red["S2"] == TablaVC{{{3, 11}, {2, 7}}}));
    assert((red["S3"] == TablaVC{{{0, 7}, {1, 4}}}));
    assert(envia(red, ruta, 5) == 4);
    const int otro = establece(red, ruta, 9);       // segundo circuito por la misma ruta
    assert(otro != 5 && envia(red, ruta, otro) == 9);
    libera(red, ruta, 5);
    assert(!envia(red, ruta, 5) && envia(red, ruta, otro) == 9);

    // D, §5.4: tablas de S1 a S4; se sigue cada conexión de extremo a extremo.
    const RedVC d{
        {"S1", {{{0, 4}, {2, 6}}, {{0, 5}, {1, 6}}, {{0, 6}, {1, 7}}, {{1, 8}, {2, 7}}, {{0, 7}, {2, 8}}}},
        {"S2", {{{0, 6}, {1, 4}}, {{0, 7}, {2, 8}}, {{0, 8}, {1, 5}}}},
        {"S3", {{{3, 6}, {2, 3}}, {{3, 7}, {1, 3}}, {{0, 4}, {3, 8}}}},
        {"S4", {{{3, 4}, {2, 8}}, {{0, 3}, {1, 8}}, {{3, 5}, {2, 9}}}}};
    const std::vector<Salto> por_s2{{"S1", 0, 2}, {"S2", 0, 1}, {"S4", 3, 2}};
    assert(envia(d, por_s2, 4) == 8 && envia(d, por_s2, 7) == 9);                  // A-F, dos veces
    assert(envia(d, {{"S1", 0, 1}, {"S3", 3, 2}, {"S4", 0, 1}}, 5) == 8);          // A-E
    assert(envia(d, {{"S1", 0, 1}, {"S3", 3, 1}}, 6) == 3);                        // A-C
    assert(envia(d, {{"S3", 0, 3}, {"S1", 1, 2}, {"S2", 0, 2}}, 4) == 8);          // B-D
}

void prueba_origen() {
    std::vector<int> h{3, 0, 1};                    // PD, §3.1.3
    assert(rota(h) == 1 && h == (std::vector{1, 3, 0}));
    assert(rota(h) == 0 && h == (std::vector{0, 1, 3}));
    assert(rota(h) == 3 && h == (std::vector{3, 0, 1}));
    std::vector<int> r{3, 0, 1};
    const std::vector<int> fija{3, 0, 1};
    std::size_t puntero = fija.size();
    for (int esperado : {1, 0, 3}) assert(recorta(r) == esperado && avanza(fija, puntero) == esperado);
    assert(r.empty() && puntero == 0);
}

void prueba_aprendizaje() {
    Conmutador s{3};
    assert((s.recibe("A", "B", 0, 0) == std::vector{1, 2}));           // B desconocido: inunda
    assert((s.recibe("B", "A", 1, 1) == std::vector{0}));              // A ya se conoce
    assert((s.recibe("A", "B", 0, 2) == std::vector{1}));
    assert(s.recibe("C", "A", 0, 3).empty());                          // mismo segmento: filtra
    assert((s.recibe("A", kBroadcast, 0, 4) == std::vector{1, 2}));
    assert((s.recibe("A", "B", 2, 5) == std::vector{1}));              // A se ha mudado
    assert((s.recibe("B", "A", 1, 6) == std::vector{2}));
    assert(s.recibe("C", "A", 0, 5 + Conmutador::kTtl).size() == 2);   // A ha caducado

    // Inundación de direcciones: con la tabla llena no se aprende a B y su tráfico se difunde.
    Conmutador lleno{3, 100};
    for (int i = 0; i < 100; ++i) lleno.recibe("falsa" + std::to_string(i), "x", 2, 0);
    lleno.recibe("B", "A", 1, 1);
    assert(!lleno.conoce("B") && (lleno.recibe("A", "B", 0, 2) == std::vector{1, 2}));
}

void prueba_arbol(std::mt19937& gen) {
    // PD, §3.2.3: siete conmutadores.
    const std::set<Enlace> pd{{1, 2}, {1, 4}, {1, 5}, {1, 6}, {1, 7}, {2, 3}, {3, 5}, {4, 6}, {5, 7}};
    RedConmutada red{pd};
    red.converge();
    assert((red.activos() == std::set<Enlace>{{1, 2}, {1, 4}, {1, 5}, {1, 6}, {1, 7}, {2, 3}}));
    assert(red.padre(3) == 2 && red.designado(3, 5) == 5 && red.designado(5, 7) == 5);
    assert(distancias(red.activos(), 3).at(7) == 3 && distancias(pd, 3).at(7) == 2);

    // Con ciclos las copias se multiplican; con el árbol se extinguen.
    const auto tormenta = inunda(pd, 4, 20), calma = inunda(red.activos(), 4, 20);
    assert(tormenta[19] > tormenta[9] && tormenta[9] > 0 && calma[19] == 0);
    int entregas = 0;
    for (int c : calma) entregas += c;
    assert(entregas == 6);                          // una sola copia a cada uno de los demás
    std::cout << "copias en transito tras 20 rondas con ciclos: " << tormenta[19] << '\n';

    red.falla(1);                                   // cae la raíz
    red.converge();
    assert(red.raiz(7) == 2 && red.raiz(4) == 4);   // la red se parte: dos árboles

    // D, §3.1.1: rejilla de seis conmutadores.
    RedConmutada rejilla{{{1, 2}, {2, 3}, {4, 5}, {5, 6}, {1, 4}, {2, 5}, {3, 6}}};
    rejilla.converge();
    assert((rejilla.activos() == std::set<Enlace>{{1, 2}, {2, 3}, {1, 4}, {2, 5}, {3, 6}}));

    // Grafos conexos al azar: el resultado es un árbol de caminos mínimos hacia el menor.
    for (int prueba = 0; prueba < 2000; ++prueba) {
        const int n = 2 + static_cast<int>(gen() % 11);
        std::set<Enlace> g;
        for (int v = 2; v <= n; ++v) g.insert({1 + static_cast<int>(gen() % static_cast<unsigned>(v - 1)), v});
        for (int k = 0; k < n; ++k) {
            const int a = 1 + static_cast<int>(gen() % static_cast<unsigned>(n));
            const int b = 1 + static_cast<int>(gen() % static_cast<unsigned>(n));
            if (a != b) g.insert(enlace(a, b));
        }
        std::vector<int> id(static_cast<std::size_t>(n) + 1);          // identificadores permutados
        for (std::size_t i = 1; i < id.size(); ++i) id[i] = static_cast<int>(i);
        std::shuffle(id.begin() + 1, id.end(), gen);
        std::set<Enlace> h;
        for (auto [a, b] : g) h.insert(enlace(id[static_cast<std::size_t>(a)], id[static_cast<std::size_t>(b)]));
        RedConmutada r{h};
        r.converge();
        const auto arbol = r.activos();
        assert(arbol.size() == r.nodos() - 1);
        assert(distancias(arbol, 1).size() == r.nodos());              // conexo y n-1 enlaces: árbol
        assert(distancias(arbol, 1) == distancias(h, 1));
    }
}

void prueba_vlan() {
    Bytes trama(64, 0xAB);
    trama[12] = 0x08; trama[13] = 0x00;             // tipo IP
    const Bytes t = etiqueta(trama, 100, 5);
    assert(t.size() == 68 && vid(t) == 100U && !vid(trama) && t[14] >> 5U == 5);
    assert(t[16] == 0x08 && t[17] == 0x00 && quita_etiqueta(t) == trama);
    assert(vid(etiqueta(t, 200)) == 200U);          // doble etiqueta: la exterior va primero
    assert(quita_etiqueta(etiqueta(t, 200)) == t);

    // PD, §3.2.5: W y X en la VLAN 100; Y y Z en la 200; el enlace troncal lleva ambas.
    const std::map<std::string, std::pair<int, unsigned>> host{
        {"W", {1, 100}}, {"Y", {1, 200}}, {"X", {2, 100}}, {"Z", {2, 200}}};
    const auto difunde = [&](const std::string& origen, const auto& hosts) {
        const auto [conmutador, color] = hosts.at(origen);
        const Bytes troncal = etiqueta(trama, color);
        std::set<std::string> reciben;
        for (const auto& [nombre, par] : hosts) {
            const unsigned visto = par.first == conmutador ? color : vid(troncal).value();
            if (nombre != origen && par.second == visto) reciben.insert(nombre);
        }
        return reciben;
    };
    assert((difunde("X", host) == std::set<std::string>{"W"}));
    auto cambiado = host;
    cambiado["Z"].second = 100;                     // basta reconfigurar un puerto
    assert((difunde("X", cambiado) == std::set<std::string>{"W", "Z"}));
}

int main() {
    std::mt19937 gen{2026};
    prueba_circuitos();
    prueba_origen();
    prueba_aprendizaje();
    prueba_arbol(gen);
    prueba_vlan();
    std::cout << "conmutacion: todas las comprobaciones superadas\n";
}
