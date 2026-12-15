// Capítulo 5: metaprogramación.
// decltype/declval/decay, rasgos de tipos, despacho por rasgos, SFINAE y enable_if,
// detección de propiedades (clásica y con requires) y magnitudes con unidades en compilación.
#include <cassert>
#include <iostream>
#include <iterator>
#include <list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// decltype y declval: tipo del resultado sin construir objetos.
template <typename A, typename B>
using TipoSuma = decltype(std::declval<A>() + std::declval<B>());
static_assert(std::is_same_v<TipoSuma<int, double>, double>);
static_assert(std::is_same_v<std::decay_t<const int&>, int>);
static_assert(std::is_same_v<std::decay_t<int[3]>, int*>);

// Despacho por rasgos (etiquetas): avance O(1) o O(n) según la categoría.
template <typename It>
void avanza(It& it, int n, std::random_access_iterator_tag) { it += n; }
template <typename It>
void avanza(It& it, int n, std::input_iterator_tag) { while (n--) ++it; }
template <typename It>
void avanza(It& it, int n) { avanza(it, n, typename std::iterator_traits<It>::iterator_category{}); }

// SFINAE con enable_if: sobrecargas para enteros y para coma flotante.
template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
std::string clasifica(T) { return "entero"; }
template <typename T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
std::string clasifica(T) { return "real"; }

// Detección clásica con void_t: ¿tiene T un método size()?
template <typename T, typename = void>
struct tiene_size : std::false_type {};
template <typename T>
struct tiene_size<T, std::void_t<decltype(std::declval<T>().size())>> : std::true_type {};
static_assert(tiene_size<std::vector<int>>::value && !tiene_size<int>::value);
// Lo mismo con requires (C++20).
template <typename T>
constexpr bool tiene_size_v = requires(T t) { t.size(); };
static_assert(tiene_size_v<std::string> && !tiene_size_v<double>);

// if constexpr: una sola plantilla con ramas descartadas en compilación.
template <typename T>
std::size_t longitud(const T& x) {
    if constexpr (tiene_size_v<T>) return x.size();
    else return 1;
}

// Magnitudes con dimensiones (masa, longitud, tiempo) comprobadas en compilación.
template <int M, int L, int T>
struct Magnitud {
    double v;
    constexpr explicit Magnitud(double x) : v{x} {}
    friend constexpr Magnitud operator+(Magnitud a, Magnitud b) { return Magnitud(a.v + b.v); }
};
template <int M1, int L1, int T1, int M2, int L2, int T2>
constexpr auto operator*(Magnitud<M1, L1, T1> a, Magnitud<M2, L2, T2> b) {
    return Magnitud<M1 + M2, L1 + L2, T1 + T2>(a.v * b.v);
}
template <int M1, int L1, int T1, int M2, int L2, int T2>
constexpr auto operator/(Magnitud<M1, L1, T1> a, Magnitud<M2, L2, T2> b) {
    return Magnitud<M1 - M2, L1 - L2, T1 - T2>(a.v / b.v);
}
using Metros = Magnitud<0, 1, 0>;
using Segundos = Magnitud<0, 0, 1>;
using Kilos = Magnitud<1, 0, 0>;
using Newtons = Magnitud<1, 1, -2>;

// Cálculo en compilación con plantillas recursivas.
template <unsigned N> struct Fib : std::integral_constant<unsigned long long, Fib<N - 1>::value + Fib<N - 2>::value> {};
template <> struct Fib<0> : std::integral_constant<unsigned long long, 0> {};
template <> struct Fib<1> : std::integral_constant<unsigned long long, 1> {};
static_assert(Fib<50>::value == 12'586'269'025ULL);

int main() {
    std::vector<int> v{1, 2, 3, 4};
    std::list<int> l{1, 2, 3, 4};
    auto iv = v.begin();
    auto il = l.begin();
    avanza(iv, 3);
    avanza(il, 3);
    assert(*iv == 4 && *il == 4);

    assert(clasifica(3) == "entero" && clasifica(2.5) == "real");
    assert(longitud(std::string("abc")) == 3 && longitud(3.0) == 1);

    constexpr Metros d{100};
    constexpr Segundos t{10};
    constexpr auto vel = d / t;
    constexpr auto acel = vel / t;
    constexpr Newtons F = Kilos{2} * acel;          // tipo comprobado: kg m s^-2
    static_assert(F.v == 2.0);
    static_assert(std::is_same_v<decltype(vel), const Magnitud<0, 1, -1>>);
    // Metros mal = d + t;                         // error de compilación: dimensiones distintas
    std::cout << "metaprogramación: todas las comprobaciones superadas\n";
}
