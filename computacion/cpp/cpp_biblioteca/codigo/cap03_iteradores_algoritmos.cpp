// Capítulo 3: iteradores y algoritmos.
// Categorías de iteradores, adaptadores, algoritmos, borrar--eliminar, rangos y vistas,
// y un iterador propio que modela std::forward_iterator.
#include <algorithm>
#include <cassert>
#include <iostream>
#include <iterator>
#include <list>
#include <numeric>
#include <ranges>
#include <sstream>
#include <string>
#include <vector>

// Iterador propio: recorre la sucesión de Collatz desde n hasta 1.
class Collatz {
    long long n;
public:
    using value_type = long long;
    using difference_type = std::ptrdiff_t;
    Collatz() : n{0} {}
    explicit Collatz(long long x) : n{x} {}
    long long operator*() const { return n; }
    Collatz& operator++() { n = (n == 1) ? 0 : (n % 2 ? 3 * n + 1 : n / 2); return *this; }
    Collatz operator++(int) { auto t = *this; ++*this; return t; }
    bool operator==(const Collatz&) const = default;
};
static_assert(std::forward_iterator<Collatz>);

int main() {
    // Categorías: concepto que cumple cada iterador.
    static_assert(std::random_access_iterator<std::vector<int>::iterator>);
    static_assert(std::bidirectional_iterator<std::list<int>::iterator>);
    static_assert(!std::random_access_iterator<std::list<int>::iterator>);
    static_assert(std::contiguous_iterator<int*>);

    std::vector<int> v{5, 3, 8, 1, 9, 2};
    std::list<int> l(v.begin(), v.end());
    auto it = l.begin();
    std::advance(it, 3);                        // O(n) en lista, O(1) en vector
    assert(*it == 1 && std::distance(l.begin(), it) == 3);

    // Adaptadores de iteradores.
    std::vector<int> copia;
    std::copy(v.begin(), v.end(), std::back_inserter(copia));
    assert(copia == v);
    std::vector<int> inv(v.rbegin(), v.rend());
    assert(inv.front() == 2);
    std::istringstream in("1 2 3 4");
    int total = std::accumulate(std::istream_iterator<int>(in), std::istream_iterator<int>(), 0);
    assert(total == 10);
    std::ostringstream out;
    std::copy(v.begin(), v.begin() + 3, std::ostream_iterator<int>(out, ","));
    assert(out.str() == "5,3,8,");

    // Algoritmos.
    std::vector<int> s = v;
    std::sort(s.begin(), s.end());
    assert(std::is_sorted(s.begin(), s.end()) && std::binary_search(s.begin(), s.end(), 8));
    assert(*std::max_element(v.begin(), v.end()) == 9);
    assert(std::count_if(v.begin(), v.end(), [](int x) { return x % 2 == 0; }) == 2);
    std::vector<int> cuad(v.size());
    std::transform(v.begin(), v.end(), cuad.begin(), [](int x) { return x * x; });
    assert(cuad[0] == 25);

    // Borrar--eliminar.
    std::vector<int> e{1, 2, 3, 2, 4, 2};
    e.erase(std::remove(e.begin(), e.end(), 2), e.end());
    assert((e == std::vector<int>{1, 3, 4}));
    std::erase_if(e, [](int x) { return x > 3; });   // C++20
    assert((e == std::vector<int>{1, 3}));

    // Rangos y vistas: perezosas y componibles.
    auto pares_al_cuadrado = v | std::views::filter([](int x) { return x % 2 == 0; })
                               | std::views::transform([](int x) { return x * x; });
    assert((std::ranges::to<std::vector>(pares_al_cuadrado) == std::vector<int>{64, 4}));
    std::ranges::sort(s, std::ranges::greater{});
    assert(s.front() == 9);
    auto primeros = std::views::iota(1) | std::views::take(5);
    assert(std::ranges::fold_left(primeros, 0, std::plus<>{}) == 15);
    std::vector<std::string> nombres{"b", "a"};
    std::vector<int> nums{2, 1};
    for (auto [n, k] : std::views::zip(nombres, nums)) assert(static_cast<int>(n[0] - 'a') + 1 == k);
    for (auto [i, x] : std::views::enumerate(v)) if (i == 4) assert(x == 9);

    // Iterador propio con algoritmos.
    std::vector<long long> tray(Collatz(6), Collatz());
    assert((tray == std::vector<long long>{6, 3, 10, 5, 16, 8, 4, 2, 1}));
    assert(*std::max_element(Collatz(27), Collatz()) == 9232);
    std::cout << "iteradores y algoritmos: todas las comprobaciones superadas\n";
}
