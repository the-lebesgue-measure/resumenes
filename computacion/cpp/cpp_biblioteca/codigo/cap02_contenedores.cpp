// Capítulo 2: contenedores.
// vector (tamaño/capacidad, invalidación), array, deque/list, adaptadores,
// map/set, contenedores no ordenados con hash propio, span y una matriz con mdspan-like.
#include <array>
#include <cassert>
#include <deque>
#include <functional>
#include <iostream>
#include <list>
#include <map>
#include <queue>
#include <set>
#include <span>
#include <stack>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Coord { int x, y; bool operator==(const Coord&) const = default; };
struct HashCoord {
    std::size_t operator()(const Coord& c) const noexcept {
        std::size_t h1 = std::hash<int>{}(c.x), h2 = std::hash<int>{}(c.y);
        return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));   // combinación de hashes
    }
};

double suma(std::span<const double> s) {        // vista sobre memoria contigua de cualquier origen
    double t = 0;
    for (double x : s) t += x;
    return t;
}

// Matriz densa en un único vector, orden por filas.
class Matriz {
    std::size_t f, c;
    std::vector<double> d;
public:
    Matriz(std::size_t f, std::size_t c) : f{f}, c{c}, d(f * c) {}
    double& operator[](std::size_t i, std::size_t j) { return d[i * c + j]; }   // C++23: [] multidimensional
    double operator[](std::size_t i, std::size_t j) const { return d[i * c + j]; }
    std::span<double> fila(std::size_t i) { return {d.data() + i * c, c}; }
    std::size_t filas() const { return f; }
};

int main() {
    // vector: crecimiento geométrico, reserve evita reasignaciones.
    std::vector<int> v;
    std::size_t reasignaciones = 0, cap = v.capacity();
    for (int i = 0; i < 1000; ++i) { v.push_back(i); if (v.capacity() != cap) { ++reasignaciones; cap = v.capacity(); } }
    assert(reasignaciones < 20);                 // O(log n) reasignaciones
    std::vector<int> w;
    w.reserve(1000);
    const int* p0 = w.data();
    for (int i = 0; i < 1000; ++i) w.push_back(i);
    assert(w.data() == p0);                      // sin reasignación: punteros válidos
    v.resize(10);
    v.shrink_to_fit();
    assert(v.size() == 10);

    std::array<int, 4> arr{4, 3, 2, 1};
    static_assert(std::tuple_size_v<decltype(arr)> == 4);

    std::deque<int> dq{2, 3};
    dq.push_front(1);
    dq.push_back(4);
    assert(dq.front() == 1 && dq.back() == 4);
    std::list<int> l{1, 2, 3};
    auto it = std::next(l.begin());
    l.insert(it, 9);                             // inserción O(1); 'it' sigue siendo válido
    assert(*it == 2 && l.size() == 4);

    // Adaptadores.
    std::stack<int> pila;
    pila.push(1); pila.push(2);
    assert(pila.top() == 2);
    std::priority_queue<int, std::vector<int>, std::greater<>> monticulo_min;
    for (int x : {5, 1, 4}) monticulo_min.push(x);
    assert(monticulo_min.top() == 1);

    // Contenedores ordenados.
    std::map<std::string, int> edad{{"Ana", 30}, {"Luis", 25}};
    edad["Eva"] = 41;
    auto [pos, insertado] = edad.try_emplace("Ana", 99);
    assert(!insertado && pos->second == 30);
    assert(edad.begin()->first == "Ana");        // ordenado por clave
    std::set<int> s{5, 1, 3};
    assert(*s.lower_bound(2) == 3 && s.contains(5));
    std::multimap<int, char> mm{{1, 'a'}, {1, 'b'}, {2, 'c'}};
    assert(mm.count(1) == 2);

    // No ordenados con hash propio.
    std::unordered_map<Coord, std::string, HashCoord> mapa;
    mapa[{0, 0}] = "origen";
    mapa[{1, 2}] = "punto";
    assert(mapa.at({1, 2}) == "punto");
    std::unordered_set<int> us{1, 2, 3};
    us.max_load_factor(0.5f);
    us.rehash(64);
    assert(us.bucket_count() >= 64 && us.contains(2));

    // span.
    std::vector<double> vd{1, 2, 3};
    double c_arr[] = {4, 5};
    assert(suma(vd) == 6 && suma(c_arr) == 9 && suma(std::span(vd).subspan(1)) == 5);

    Matriz M(3, 4);
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 4; ++j) M[i, j] = static_cast<double>(i * 10 + j);
    assert((M[2, 3] == 23 && suma(M.fila(1)) == 10 + 11 + 12 + 13));
    std::cout << "contenedores: todas las comprobaciones superadas\n";
}
