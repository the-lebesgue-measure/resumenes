// Capítulo 7: catálogo de algoritmos de la STL (Duffy, caps. 17--18).
// bind frente a lambdas, búsquedas, copia/transformación/generación, eliminación,
// mutadores (rotate, permutaciones, shuffle, partition), numéricos, ordenación parcial,
// nth_element, montículos, búsqueda binaria con recuento de comparaciones y operaciones de conjuntos.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <functional>
#include <iostream>
#include <iterator>
#include <numeric>
#include <random>
#include <vector>

double descuento(double tasa, double t, double flujo) { return flujo * std::exp(-tasa * t); }

int main() {
    using namespace std::placeholders;
    // bind: fija la tasa y reordena argumentos; la lambda equivalente es más clara.
    auto vp_bind = std::bind(descuento, 0.05, _2, _1);       // vp(flujo, t)
    auto vp_lambda = [](double flujo, double t) { return descuento(0.05, t, flujo); };
    assert(vp_bind(100.0, 2.0) == vp_lambda(100.0, 2.0));

    std::vector<int> v{4, 8, 15, 16, 23, 42, 8, 8};
    // No modificadores.
    assert(std::count(v.begin(), v.end(), 8) == 3);
    auto [mn, mx] = std::minmax_element(v.begin(), v.end());
    assert(*mn == 4 && *mx == 42);
    std::vector<int> patron{15, 16};
    assert(std::search(v.begin(), v.end(), patron.begin(), patron.end()) - v.begin() == 2);
    assert(std::search_n(v.begin(), v.end(), 2, 8) - v.begin() == 6);
    assert(*std::adjacent_find(v.begin(), v.end()) == 8);
    assert(std::all_of(v.begin(), v.end(), [](int x) { return x > 0; }));
    std::vector<int> w = v;
    std::swap(w[0], w[1]);
    assert(std::is_permutation(v.begin(), v.end(), w.begin()));

    // Modificadores.
    std::vector<int> pares;
    std::copy_if(v.begin(), v.end(), std::back_inserter(pares), [](int x) { return x % 2 == 0; });
    assert(pares.size() == 6);
    std::vector<int> g(5);
    std::iota(g.begin(), g.end(), 1);
    std::vector<int> suma(5);
    std::transform(g.begin(), g.end(), g.rbegin(), suma.begin(), std::plus<>{});
    assert(std::all_of(suma.begin(), suma.end(), [](int x) { return x == 6; }));
    std::replace_if(g.begin(), g.end(), [](int x) { return x > 3; }, 0);
    assert((g == std::vector<int>{1, 2, 3, 0, 0}));
    std::vector<int> u{1, 1, 2, 2, 2, 3, 1};
    u.erase(std::unique(u.begin(), u.end()), u.end());     // solo consecutivos
    assert((u == std::vector<int>{1, 2, 3, 1}));

    // Mutadores.
    std::vector<int> r{1, 2, 3, 4, 5};
    std::rotate(r.begin(), r.begin() + 2, r.end());
    assert((r == std::vector<int>{3, 4, 5, 1, 2}));
    std::vector<int> p{1, 2, 3, 4};
    int permutaciones = 0;
    do { ++permutaciones; } while (std::next_permutation(p.begin(), p.end()));
    assert(permutaciones == 24 && std::is_sorted(p.begin(), p.end()));
    std::mt19937 gen(7);
    std::shuffle(p.begin(), p.end(), gen);
    assert(std::is_permutation(p.begin(), p.end(), std::vector<int>{1, 2, 3, 4}.begin()));
    std::vector<int> q{1, 2, 3, 4, 5, 6};
    auto frontera = std::stable_partition(q.begin(), q.end(), [](int x) { return x % 2 == 0; });
    assert((q == std::vector<int>{2, 4, 6, 1, 3, 5}) && frontera - q.begin() == 3);
    assert(std::partition_point(q.begin(), q.end(), [](int x) { return x % 2 == 0; }) == frontera);

    // Numéricos.
    std::vector<double> x{1, 2, 3}, y{4, 5, 6};
    assert(std::inner_product(x.begin(), x.end(), y.begin(), 0.0) == 32);
    std::vector<double> ps(3), dif(3);
    std::partial_sum(x.begin(), x.end(), ps.begin());
    std::adjacent_difference(ps.begin(), ps.end(), dif.begin());
    assert(dif == x);                                       // inversas
    std::vector<double> dec{0.5, 0.5};
    assert(std::accumulate(dec.begin(), dec.end(), 0) == 0);      // ¡init int trunca!
    assert(std::accumulate(dec.begin(), dec.end(), 0.0) == 1.0);

    // Ordenación parcial y estadísticos de orden.
    std::vector<int> datos(1000);
    std::iota(datos.begin(), datos.end(), 0);
    std::shuffle(datos.begin(), datos.end(), gen);
    auto top = datos;
    std::partial_sort(top.begin(), top.begin() + 5, top.end(), std::greater<>{});
    assert((std::vector<int>(top.begin(), top.begin() + 5) == std::vector<int>{999, 998, 997, 996, 995}));
    auto med = datos;
    std::nth_element(med.begin(), med.begin() + 500, med.end());
    assert(med[500] == 500);
    assert(std::all_of(med.begin(), med.begin() + 500, [](int a) { return a < 500; }));
    std::vector<int> h{3, 1, 4, 1, 5};
    std::make_heap(h.begin(), h.end());
    assert(h.front() == 5);
    std::pop_heap(h.begin(), h.end());
    assert(h.back() == 5 && h.front() == 4);

    // Búsqueda binaria: como mucho floor(log2 n) + 1 comparaciones.
    std::vector<int> ord(1'000'000);
    std::iota(ord.begin(), ord.end(), 0);
    int comparaciones = 0;
    auto lb = std::lower_bound(ord.begin(), ord.end(), 777'777, [&](int a, int b) { ++comparaciones; return a < b; });
    assert(*lb == 777'777 && comparaciones <= static_cast<int>(std::floor(std::log2(ord.size()))) + 1);

    // Operaciones de conjuntos sobre rangos ordenados.
    std::vector<int> A{1, 2, 3, 5, 8}, B{2, 3, 4, 8};
    std::vector<int> inter, uni, dif2;
    std::set_intersection(A.begin(), A.end(), B.begin(), B.end(), std::back_inserter(inter));
    std::set_union(A.begin(), A.end(), B.begin(), B.end(), std::back_inserter(uni));
    std::set_difference(A.begin(), A.end(), B.begin(), B.end(), std::back_inserter(dif2));
    assert((inter == std::vector<int>{2, 3, 8}) && uni.size() == 6 && (dif2 == std::vector<int>{1, 5}));
    assert(std::includes(uni.begin(), uni.end(), A.begin(), A.end()));
    std::cout << "algoritmos: búsqueda binaria con " << comparaciones << " comparaciones; todo correcto\n";
}
