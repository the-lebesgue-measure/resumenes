// Capítulo 5: encaminamiento.
// Vector de distancias (reglas, cuenta al infinito, horizonte dividido, DSDV),
// estado de enlace (inundación fiable y SPF), agregación por proveedor y BGP.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using Gen = std::mt19937;
int azar(Gen& g, int n) { return static_cast<int>(g() % static_cast<unsigned>(n)); }

// ---------- Red: grafo no dirigido con costes ----------
struct Enlace { char a, b; int coste; };

class Red {
    std::map<char, std::map<char, int>> v_;

public:
    Red() = default;
    Red(std::initializer_list<Enlace> enlaces) { for (const Enlace& e : enlaces) une(e.a, e.b, e.coste); }
    void une(char a, char b, int coste) { v_[a][b] = coste; v_[b][a] = coste; }
    void corta(char a, char b) { v_[a].erase(b); v_[b].erase(a); }
    const std::map<char, int>& vecinos(char x) const { return v_.at(x); }
    const std::map<char, std::map<char, int>>& nodos() const { return v_; }
};

Red red_al_azar(Gen& g, int n) {
    Red r;
    for (int i = 1; i < n; ++i)
        r.une(static_cast<char>('A' + i), static_cast<char>('A' + azar(g, i)), 1 + azar(g, 9));
    for (int i = 0; i < n; ++i) {
        const int a = azar(g, n), b = azar(g, n);
        if (a != b) r.une(static_cast<char>('A' + a), static_cast<char>('A' + b), 1 + azar(g, 9));
    }
    return r;
}

// ---------- Vector de distancias ----------
constexpr int infinito = 1'000'000;
struct Ruta { char salto{}; int coste{infinito}; bool operator==(const Ruta&) const = default; };
using Informe = std::map<char, int>;                // destino -> coste

enum class Horizonte { ninguno, dividido, envenenado };

struct EncaminadorDV {
    std::map<char, Ruta> tabla;
    int tope = infinito;                            // valor que se toma como infinito

    // Las tres reglas. Devuelve si la tabla ha cambiado.
    bool recibe(char vecino, int coste_enlace, const Informe& informe) {
        bool cambio = false;
        for (const auto& [d, cd] : informe) {
            const int c = std::min(tope, cd + coste_enlace);
            const auto it = tabla.find(d);
            if (it == tabla.end()) {
                if (c < tope) { tabla[d] = {vecino, c}; cambio = true; }        // 1: destino nuevo
            } else if (c < it->second.coste) {
                it->second = {vecino, c}; cambio = true;                        // 2: coste menor
            } else if (it->second.salto == vecino && c > it->second.coste) {
                it->second.coste = c; cambio = true;                            // 3: malas noticias
            }
        }
        return cambio;
    }
    Informe informe_para(char vecino, Horizonte h) const {
        Informe i;
        for (const auto& [d, r] : tabla) {
            if (r.salto == vecino && d != vecino && h == Horizonte::dividido) continue;
            i[d] = r.salto == vecino && h == Horizonte::envenenado ? tope : r.coste;
        }
        return i;
    }
};

struct RedDV {
    Red red;
    std::map<char, EncaminadorDV> r;
    Horizonte horizonte = Horizonte::ninguno;

    explicit RedDV(Red inicial, int tope = infinito, Horizonte h = Horizonte::ninguno)
        : red{std::move(inicial)}, horizonte{h} {
        for (const auto& [x, vecinos] : red.nodos()) {
            r[x].tope = tope;
            r[x].tabla[x] = {x, 0};
            for (const auto& [y, c] : vecinos) r[x].tabla[y] = {y, c};
        }
    }
    bool informa(char de, char a) {
        return r[a].recibe(de, red.vecinos(a).at(de), r[de].informe_para(a, horizonte));
    }
    // Todos informan a la vez, con lo que sabían al empezar la ronda.
    bool ronda() {
        const auto antes = r;
        bool cambio = false;
        for (const auto& [x, vecinos] : red.nodos())
            for (const auto& [y, c] : vecinos) cambio |= r[y].recibe(x, c, antes.at(x).informe_para(y, horizonte));
        return cambio;
    }
    int converge(int maximo = 10'000) { int n = 0; while (n < maximo && ronda()) ++n; return n; }
    void corta(char a, char b) {
        red.corta(a, b);
        for (const auto& [x, y] : {std::pair{a, b}, {b, a}})
            for (auto& [d, ruta] : r[x].tabla) if (ruta.salto == y) ruta.coste = r[x].tope;
    }
};

// ---------- DSDV: cada destino numera sus anuncios ----------
struct RutaDS { char salto{}; int coste{infinito}; int numero{}; };
struct RedDSDV {
    Red red;
    std::map<char, std::map<char, RutaDS>> t;

    explicit RedDSDV(Red inicial) : red{std::move(inicial)} {
        for (const auto& [x, vecinos] : red.nodos()) t[x][x] = {x, 0, 0};
    }
    void numera(char x) { t[x][x].numero += 2; }    // pares: destino alcanzable
    void informa(char de, char a) {
        const int enlace = red.vecinos(a).at(de);
        for (const auto& [d, nueva] : t[de]) {
            if (d == a) continue;
            const int c = std::min(infinito, nueva.coste + enlace);
            const auto it = t[a].find(d);
            const bool gana = it == t[a].end() || nueva.numero > it->second.numero
                || (nueva.numero == it->second.numero && (c < it->second.coste || it->second.salto == de));
            if (gana) t[a][d] = {de, c, nueva.numero};
        }
    }
    void corta(char a, char b) {
        red.corta(a, b);
        for (const auto& [x, y] : {std::pair{a, b}, {b, a}})
            for (auto& [d, ruta] : t[x])
                if (ruta.salto == y && ruta.coste < infinito) ruta = {y, infinito, ruta.numero + 1};
    }
};

// Sigue los saltos hacia d. Devuelve el coste real, infinito si no hay ruta,
// o nada si el paquete cae en un ciclo.
template <class Siguiente>
std::optional<int> recorre(const Red& red, char x, char d, const Siguiente& siguiente) {
    int total = 0;
    std::set<char> vistos;
    while (x != d) {
        if (!vistos.insert(x).second) return std::nullopt;
        const std::optional<char> y = siguiente(x);
        if (!y || !red.vecinos(x).contains(*y)) return infinito;
        total += red.vecinos(x).at(*y);
        x = *y;
    }
    return total;
}

// ---------- Estado de enlace ----------
struct LSP { char origen{}; std::uint64_t numero{}; std::map<char, int> vecinos; };

// SPF con listas de rutas provisionales y confirmadas; el salto se hereda.
std::map<char, Ruta> spf(const std::map<char, LSP>& mapa, char s) {
    std::map<char, Ruta> confirmada{{s, {s, 0}}}, provisional;
    char actual = s;
    while (true) {
        if (const auto lsp = mapa.find(actual); lsp != mapa.end())
            for (const auto& [n, c] : lsp->second.vecinos) {
                if (confirmada.contains(n)) continue;
                const Ruta nueva{actual == s ? n : confirmada[actual].salto, confirmada[actual].coste + c};
                const auto [it, es_nueva] = provisional.try_emplace(n, nueva);
                if (!es_nueva && nueva.coste < it->second.coste) it->second = nueva;
            }
        if (provisional.empty()) return confirmada;
        const auto mejor = std::ranges::min_element(provisional, {}, [](const auto& e) { return e.second.coste; });
        actual = mejor->first;
        confirmada.insert(*mejor);
        provisional.erase(mejor);
    }
}

struct RedLS {
    Red red;
    std::map<char, std::map<char, LSP>> base;       // lo que sabe cada nodo
    struct Envio { char de, a; LSP lsp; };
    std::deque<Envio> en_vuelo;
    std::size_t transmisiones = 0;

    explicit RedLS(Red inicial) : red{std::move(inicial)} {}
    void difunde(char x, char excepto, const LSP& lsp) {
        for (const auto& [y, c] : red.vecinos(x)) if (y != excepto) en_vuelo.push_back({x, y, lsp});
    }
    void anuncia(char x) {
        const auto it = base[x].find(x);
        const LSP lsp{x, it == base[x].end() ? 1 : it->second.numero + 1, red.vecinos(x)};
        base[x][x] = lsp;
        difunde(x, x, lsp);
    }
    void entrega(std::size_t i) {
        const Envio e = en_vuelo[i];
        en_vuelo.erase(en_vuelo.begin() + static_cast<std::ptrdiff_t>(i));
        ++transmisiones;
        const auto it = base[e.a].find(e.lsp.origen);
        if (it != base[e.a].end() && it->second.numero >= e.lsp.numero) return;
        base[e.a][e.lsp.origen] = e.lsp;
        // Un nodo que rearranca y recibe su LSP antiguo continúa la numeración.
        if (e.a == e.lsp.origen) anuncia(e.a);
        else difunde(e.a, e.de, e.lsp);
    }
    void estabiliza(Gen& g) {
        while (!en_vuelo.empty()) entrega(static_cast<std::size_t>(azar(g, static_cast<int>(en_vuelo.size()))));
    }
};

// ---------- Prefijos (véase el capítulo 4) ----------
struct Prefijo {
    std::uint32_t dir{}; int k{};
    bool contiene(std::uint32_t d) const { return k == 0 || (d ^ dir) >> (32 - k) == 0; }
};
constexpr std::uint32_t ip(unsigned a, unsigned b, unsigned c, unsigned d) { return a << 24 | b << 16 | c << 8 | d; }
using TablaIP = std::vector<std::pair<Prefijo, std::string>>;
std::string busca(const TablaIP& t, std::uint32_t d) {
    std::string mejor = "-";
    int k = -1;
    for (const auto& [p, salto] : t) if (p.contiene(d) && p.k > k) { k = p.k; mejor = salto; }
    return mejor;
}

// ---------- BGP: vector de caminos con relaciones comerciales ----------
enum class Es { cliente, par, proveedor };          // qué es el vecino para mí

struct RedBGP {
    std::map<int, std::map<int, Es>> v;
    std::map<int, std::vector<int>> elegida;        // camino hasta el origen, sin incluirse
    bool filtra = true;                             // aplicar las reglas de exportación

    void cliente_de(int cliente, int proveedor) {
        v[cliente][proveedor] = Es::proveedor;
        v[proveedor][cliente] = Es::cliente;
    }
    void pares(int a, int b) { v[a][b] = Es::par; v[b][a] = Es::par; }

    // x anuncia su ruta a y si es propia o de un cliente, o si y es su cliente.
    bool exporta(int x, int y) const {
        const auto& camino = elegida.at(x);
        return !filtra || camino.empty() || v.at(x).at(camino.front()) == Es::cliente || v.at(x).at(y) == Es::cliente;
    }
    // Filtro de ciclos; preferencia local; longitud del camino; menor número de AS.
    bool decide(int x, int origen) {
        if (x == origen) return false;
        std::optional<std::tuple<Es, std::size_t, int>> mejor;
        std::vector<int> camino;
        for (const auto& [y, que_es] : v[x]) {
            if (!elegida.contains(y) || !exporta(y, x)) continue;
            const auto& resto = elegida[y];
            if (std::ranges::contains(resto, x)) continue;
            const std::tuple clave{que_es, resto.size(), y};
            if (!mejor || clave < *mejor) {
                mejor = clave;
                camino = resto;
                camino.insert(camino.begin(), y);
            }
        }
        const auto it = elegida.find(x);
        if (!mejor) { if (it == elegida.end()) return false; elegida.erase(it); return true; }
        if (it != elegida.end() && it->second == camino) return false;
        elegida[x] = camino;
        return true;
    }
    bool converge(int origen, Gen& g, int maximo = 1000) {
        elegida = {{origen, {}}};
        std::vector<int> orden;
        for (const auto& [x, vecinos] : v) orden.push_back(x);
        for (int i = 0; i < maximo; ++i) {
            std::ranges::shuffle(orden, g);
            bool cambio = false;
            for (const int x : orden) cambio |= decide(x, origen);
            if (!cambio) return true;
        }
        return false;
    }
    // Sube, como mucho un enlace entre pares, y baja.
    bool sin_valles(int x) const {
        bool bajando = false;
        for (const int y : elegida.at(x)) {
            const Es e = v.at(x).at(y);
            if (bajando && e != Es::cliente) return false;
            if (e != Es::proveedor) bajando = true;
            x = y;
        }
        return true;
    }
};

// Cada AS puede llegar a D directamente por AS0 o, mejor, por el vecino que prefiere,
// que solo le sirve si ese vecino está usando su ruta directa.
struct Preferencias {
    std::vector<std::size_t> prefiere;
    using Estado = std::vector<bool>;               // true: por el vecino
    bool mejor(const Estado& e, std::size_t i) const { return !e[prefiere[i]]; }
    bool estable(const Estado& e) const {
        for (std::size_t i = 0; i < e.size(); ++i) if (e[i] != mejor(e, i)) return false;
        return true;
    }
    int estables() const {
        int n = 0;
        for (unsigned m = 0; m < 1U << prefiere.size(); ++m) {
            Estado e;
            for (std::size_t i = 0; i < prefiere.size(); ++i) e.push_back(m >> i & 1);
            n += estable(e);
        }
        return n;
    }
};

// ---------- Pruebas ----------
const Red red_pd{{'A','B',1}, {'A','C',1}, {'A','E',1}, {'A','F',1}, {'B','C',1}, {'C','D',1}, {'D','G',1}, {'F','G',1}};

void prueba_reglas() {
    // D, §13.1.5: S informa a R por un enlace de coste 1.
    EncaminadorDV r;
    r.tabla = {{'A', {'S', 3}}, {'B', {'T', 4}}, {'C', {'S', 5}}, {'D', {'U', 6}}};
    r.recibe('S', 1, {{'A', 2}, {'B', 3}, {'C', 5}, {'D', 4}, {'E', 2}});
    assert((r.tabla == std::map<char, Ruta>{{'A', {'S', 3}}, {'B', {'T', 4}}, {'C', {'S', 6}},
                                           {'D', {'S', 5}}, {'E', {'S', 3}}}));
    // PD, §3.4.2: tablas iniciales y finales.
    RedDV pd{red_pd};
    assert(!pd.r['A'].tabla.contains('D'));
    assert(pd.converge() == 2);
    assert((pd.r['A'].tabla['D'] == Ruta{'C', 2} && pd.r['A'].tabla['G'] == Ruta{'F', 2}));
    assert(pd.r['B'].tabla['G'].coste == 3 && pd.r['E'].tabla['D'].coste == 3);
    // Cae F-G: A pasa a llegar a G en 3 saltos, y F, en 4.
    pd.corta('F', 'G');
    pd.converge();
    assert((pd.r['A'].tabla['G'] == Ruta{'C', 3} && pd.r['F'].tabla['G'] == Ruta{'A', 4}));

    // D, §13.1.3: enlaces con peso.
    RedDV pesos{Red{{'A','C',2}, {'A','B',8}, {'C','D',1}, {'B','D',3}}};
    pesos.converge();
    assert((pesos.r['A'].tabla['B'] == Ruta{'C', 6} && pesos.r['B'].tabla['A'] == Ruta{'D', 6}));
}

void prueba_infinito() {
    // PD, §3.4.2: cae A-E y nadie más llega a E. Se cuenta hasta el infinito elegido.
    int anteriores = 0;
    for (const int tope : {16, 32, 64}) {
        RedDV r{red_pd, tope};
        r.converge();
        r.corta('A', 'E');
        const int rondas = r.converge();
        for (const char x : {'A', 'B', 'C', 'D', 'F', 'G'}) assert(r.r[x].tabla['E'].coste == tope);
        assert(rondas >= tope - 5 && rondas > anteriores);
        anteriores = rondas;
    }
    // D - A - B: cae D-A. Sin horizonte dividido hay ciclo si B informa primero.
    for (const Horizonte h : {Horizonte::ninguno, Horizonte::dividido, Horizonte::envenenado}) {
        RedDV r{Red{{'D','A',1}, {'A','B',1}}, 16, h};
        r.converge();
        r.corta('D', 'A');
        r.informa('B', 'A');
        assert((r.r['A'].tabla['D'].coste == 3) == (h == Horizonte::ninguno));
    }
    // D, §13.2.1.1: triángulo A, B, C con D unido a A. El horizonte dividido no basta.
    RedDV t{Red{{'D','A',1}, {'A','B',1}, {'B','C',1}, {'A','C',1}}, 16, Horizonte::dividido};
    t.converge();
    t.corta('D', 'A');
    t.informa('A', 'B'); t.informa('C', 'B');
    assert((t.r['B'].tabla['D'] == Ruta{'C', 3}));
    t.informa('B', 'A');
    assert((t.r['A'].tabla['D'] == Ruta{'B', 4}));
    t.informa('A', 'C');
    assert((t.r['C'].tabla['D'] == Ruta{'A', 5}));      // A -> B -> C -> A
    const auto salto = [&](char x) { return std::optional{t.r[x].tabla['D'].salto}; };
    assert(!recorre(t.red, 'A', 'D', salto));
}

std::map<char, LSP> mapa_de(const Red& red) {
    std::map<char, LSP> m;
    for (const auto& [x, vecinos] : red.nodos()) m[x] = {x, 1, vecinos};
    return m;
}

void prueba_costes(Gen& g) {
    // D, §13.3: en una red estable con rutas mínimas, el coste anunciado es el real.
    for (int caso = 0; caso < 300; ++caso) {
        RedDV r{red_al_azar(g, 3 + azar(g, 8))};
        r.converge();
        const auto mapa = mapa_de(r.red);
        for (auto& [x, enc] : r.r) {
            const auto s = spf(mapa, x);
            for (const auto& [d, ruta] : enc.tabla) {
                assert(ruta.coste == s.at(d).coste);    // ambos métodos coinciden
                const auto dv = [&](char y) { return std::optional{r.r[y].tabla[d].salto}; };
                const auto ls = [&](char y) { return std::optional{spf(mapa, y).at(d).salto}; };
                assert(recorre(r.red, x, d, dv) == ruta.coste && recorre(r.red, x, d, ls) == ruta.coste);
            }
        }
    }
    // Aceptar rutas un 10 % peores rompe la propiedad: A y B se eligen mutuamente.
    const Red red{{'A','B',1}, {'A','C',1}, {'B','C',1}, {'C','D',20}};
    const std::map<char, char> salto{{'A', 'B'}, {'B', 'A'}, {'C', 'D'}};
    const auto s = spf(mapa_de(red), 'A');
    assert(s.at('D').coste == 21 && 1 + 21 <= 21 * 1.1);
    assert(!recorre(red, 'A', 'D', [&](char x) { return std::optional{salto.at(x)}; }));
}

void prueba_dsdv(Gen& g) {
    // Con informes y cortes en cualquier orden, nunca aparece un ciclo.
    std::size_t recorridos = 0;
    for (int caso = 0; caso < 300; ++caso) {
        RedDSDV r{red_al_azar(g, 3 + azar(g, 6))};
        std::vector<char> nodos;
        for (const auto& [x, vecinos] : r.red.nodos()) nodos.push_back(x);
        const auto alguno = [&] { return nodos[static_cast<std::size_t>(azar(g, static_cast<int>(nodos.size())))]; };
        for (int paso = 0; paso < 400; ++paso) {
            const char x = alguno();
            const auto& vecinos = r.red.vecinos(x);
            if (vecinos.empty()) continue;
            const char y = std::next(vecinos.begin(), azar(g, static_cast<int>(vecinos.size())))->first;
            if (azar(g, 100) == 0) r.corta(x, y);
            else if (azar(g, 5) == 0) r.numera(x);
            else r.informa(x, y);
            for (const char d : nodos) {
                const auto salto = [&](char z) -> std::optional<char> {
                    const auto it = r.t[z].find(d);
                    if (it == r.t[z].end() || it->second.coste == infinito) return std::nullopt;
                    return it->second.salto;
                };
                assert(recorre(r.red, y, d, salto));
                ++recorridos;
            }
        }
    }
    assert(recorridos > 100'000);
}

void prueba_estado_enlace(Gen& g) {
    // PD, §3.4.3: tabla de D.
    const Red red{{'A','B',5}, {'A','C',10}, {'B','C',3}, {'B','D',11}, {'C','D',2}};
    assert((spf(mapa_de(red), 'D') == std::map<char, Ruta>{{'A', {'C', 10}}, {'B', {'C', 5}}, {'C', {'C', 2}}, {'D', {'D', 0}}}));
    // D, §13.5.1: los tres ejemplos.
    const auto costes = [](const Red& r) {
        std::array<int, 3> c{};
        const auto s = spf(mapa_de(r), 'A');
        for (std::size_t i = 0; i < 3; ++i) c[i] = s.at(static_cast<char>('B' + i)).coste;
        return c;
    };
    assert((costes(Red{{'A','B',3}, {'A','C',10}, {'A','D',11}, {'B','C',4}, {'B','D',9}, {'C','D',2}}) == std::array{3, 7, 9}));
    assert((costes(Red{{'A','B',3}, {'A','D',8}, {'B','C',2}, {'B','D',3}}) == std::array{3, 5, 6}));
    assert((costes(Red{{'A','B',3}, {'A','D',4}, {'B','C',3}, {'C','D',1}}) == std::array{3, 5, 4}));

    // Inundación con entregas desordenadas, cortes y rearranques.
    for (int caso = 0; caso < 200; ++caso) {
        RedLS r{red_al_azar(g, 4 + azar(g, 6))};
        std::vector<char> nodos;
        for (const auto& [x, vecinos] : r.red.nodos()) nodos.push_back(x);
        for (const char x : nodos) r.anuncia(x);
        const std::size_t antes = r.en_vuelo.size();
        assert(antes > 0);
        r.estabiliza(g);
        for (const char x : nodos) assert(r.base[x].size() == nodos.size());

        // Cada LSP cruza cada enlace una o dos veces.
        std::size_t enlaces = 0;
        for (const char x : nodos) enlaces += r.red.vecinos(x).size();
        enlaces /= 2;
        r.transmisiones = 0;
        r.anuncia(nodos[0]);
        r.estabiliza(g);
        assert(r.transmisiones >= nodos.size() - 1 && r.transmisiones <= 2 * enlaces);

        // Un nodo pierde la memoria: al recibir su LSP antiguo, retoma la numeración.
        const char x = nodos.back();
        r.anuncia(x);
        r.estabiliza(g);
        const std::uint64_t numero = r.base[x][x].numero;
        r.base[x].clear();
        r.anuncia(x);
        const char y = r.red.vecinos(x).begin()->first;
        for (const auto& [o, lsp] : std::map{r.base[y]}) r.en_vuelo.push_back({y, x, lsp});
        r.estabiliza(g);
        for (const char z : nodos) assert(r.base[z].at(x).numero > numero);

        // Cambio de topología: todas las bases vuelven a coincidir con la red.
        const char v = r.red.vecinos(x).begin()->first;
        r.red.une(x, v, 50);
        r.anuncia(x); r.anuncia(v);
        r.estabiliza(g);
        for (const char z : nodos)
            for (const char w : nodos) assert(r.base[z].at(w).vecinos == r.red.vecinos(w));
    }
}

void prueba_proveedores() {
    // D, §14.4 y §14.4.2
    const TablaIP p0{{{ip(200,0,0,0), 16}, "A"}, {{ip(200,1,0,0), 16}, "B"}, {{ip(200,2,16,0), 20}, "C"},
                     {{ip(201,0,0,0), 8}, "P1"}, {{ip(202,0,0,0), 8}, "P2"}};
    assert(busca(p0, ip(200,2,17,9)) == "C" && busca(p0, ip(201,1,2,3)) == "P1" && busca(p0, ip(200,9,0,1)) == "-");
    // C se pasa a P1 sin cambiar de direcciones: basta una entrada más específica en P2.
    TablaIP p2{{{ip(200,0,0,0), 8}, "P0"}, {{ip(201,0,0,0), 8}, "P1"}};
    assert(busca(p2, ip(200,2,17,9)) == "P0");
    p2.push_back({{ip(200,2,16,0), 20}, "P1"});
    assert(busca(p2, ip(200,2,17,9)) == "P1" && busca(p2, ip(200,2,32,1)) == "P0");
    // D, §14.1: cuatro /24 contiguos equivalen a un /22.
    const Prefijo p{ip(200,7,0,0), 22};
    assert(p.contiene(ip(200,7,3,255)) && !p.contiene(ip(200,7,4,0)));

    // PD, §4.1.2: el encaminador B combina iBGP con el protocolo interior.
    const std::map<std::string, char> ibgp{{"18.0/16", 'E'}, {"12.5.5/24", 'A'}, {"128.34/16", 'D'}, {"128.69/16", 'A'}};
    const Red as{{'A','B',1}, {'B','C',1}, {'C','E',1}, {'C','D',1}, {'A','D',1}};
    std::map<std::string, char> combinada;
    const auto igp = spf(mapa_de(as), 'B');
    for (const auto& [prefijo, borde] : ibgp) combinada[prefijo] = igp.at(borde).salto;
    assert(combinada["18.0/16"] == 'C' && combinada["12.5.5/24"] == 'A' && combinada["128.69/16"] == 'A');
    assert(igp.at('D').coste == 2);                 // D está a 2 por A y por C: el libro elige C
}

void prueba_bgp(Gen& g) {
    // PD, §4.1.2: AS1 troncal; AS2 y AS3 regionales; AS4-5 y AS6-7, sus clientes; enlace 2-3.
    RedBGP r;
    r.cliente_de(2, 1); r.cliente_de(3, 1); r.cliente_de(4, 2); r.cliente_de(5, 2);
    r.cliente_de(6, 3); r.cliente_de(7, 3); r.pares(2, 3);
    assert(r.converge(4, g));
    assert((r.elegida[1] == std::vector{2, 4} && r.elegida[7] == std::vector{3, 2, 4}));
    // AS2 rechaza cualquier camino en el que ya aparece.
    r.elegida[3] = {1, 2, 4};
    r.elegida.erase(4);
    r.filtra = false;
    r.decide(2, 4);
    assert(!r.elegida.contains(2));

    // Jerarquías al azar: hay convergencia y ningún camino tiene valles.
    int con_valles = 0, sin_ruta = 0;
    for (int caso = 0; caso < 400; ++caso) {
        RedBGP b;
        const int n = 6 + azar(g, 15);
        for (int i = 1; i < n; ++i) for (int k = 0; k < 2; ++k) b.cliente_de(i, azar(g, i));
        for (int i = 0; i < n; ++i) {
            const int a = azar(g, n), c = azar(g, n);
            if (a != c && !b.v[a].contains(c)) b.pares(a, c);
        }
        const int origen = azar(g, n);
        assert(b.converge(origen, g));
        for (const auto& [x, camino] : b.elegida) assert(b.sin_valles(x));
        sin_ruta += n - static_cast<int>(b.elegida.size());
        b.filtra = false;                           // si todos lo exportan todo, aparecen valles
        if (b.converge(origen, g))
            con_valles += std::ranges::any_of(b.elegida, [&](const auto& e) { return !b.sin_valles(e.first); });
    }
    assert(sin_ruta == 0 && con_valles > 0);

    // D, §15.11: dos estados estables en el primer ejemplo y ninguno en el segundo.
    const Preferencias dos{{1, 0}}, tres{{2, 0, 1}};
    assert(dos.estables() == 2 && tres.estables() == 0);
    Preferencias::Estado e{false, false};
    for (int i = 0; i < 100; ++i) {                 // si cambian a la vez, oscilan
        const Preferencias::Estado previo = e;
        for (std::size_t k = 0; k < 2; ++k) e[k] = dos.mejor(previo, k);
        assert(!dos.estable(e));
    }
    e[0] = dos.mejor(e, 0); e[1] = dos.mejor(e, 1); // de uno en uno, se estabiliza
    assert(dos.estable(e));
}

int main() {
    Gen g{2026};
    prueba_reglas();
    prueba_infinito();
    prueba_costes(g);
    prueba_dsdv(g);
    prueba_estado_enlace(g);
    prueba_proveedores();
    prueba_bgp(g);
    std::cout << "encaminamiento: todas las comprobaciones superadas\n";
}
