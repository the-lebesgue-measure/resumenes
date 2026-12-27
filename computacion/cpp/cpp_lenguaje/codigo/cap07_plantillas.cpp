// Capítulo 7: plantillas.
// Plantillas de función y de clase, especialización, parámetros que no son tipos,
// polinomios sobre un cuerpo genérico, paquetes de parámetros, conceptos y CRTP.
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

template <typename T>
T maximo(T a, T b) { return a < b ? b : a; }

// Especialización explícita para cadenas de C: compara contenido, no punteros.
template <>
const char* maximo(const char* a, const char* b) { return std::string(a) < b ? b : a; }

// Parámetro que no es tipo: tamaño en compilación.
template <typename T, std::size_t N>
struct VectorFijo {
    std::array<T, N> v{};
    constexpr T producto_escalar(const VectorFijo& o) const {
        T s{};
        for (std::size_t i = 0; i < N; ++i) s += v[i] * o.v[i];
        return s;
    }
};

// Concepto de cuerpo (requisitos sintácticos).
template <typename T>
concept Cuerpo = requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
    { a - b } -> std::convertible_to<T>;
    { a * b } -> std::convertible_to<T>;
    { a / b } -> std::convertible_to<T>;
    T{0};
    T{1};
};

// Aritmética módulo un primo p: un cuerpo finito.
template <int P>
struct Zp {
    int v;
    constexpr Zp(int x = 0) : v{((x % P) + P) % P} {}
    friend constexpr Zp operator+(Zp a, Zp b) { return a.v + b.v; }
    friend constexpr Zp operator-(Zp a, Zp b) { return a.v - b.v; }
    friend constexpr Zp operator*(Zp a, Zp b) { return static_cast<int>(1LL * a.v * b.v % P); }
    friend constexpr Zp inverso(Zp a) {           // pequeño teorema de Fermat: a^(p-2)
        Zp r = 1, b = a;
        for (int e = P - 2; e > 0; e >>= 1, b = b * b) if (e & 1) r = r * b;
        return r;
    }
    friend constexpr Zp operator/(Zp a, Zp b) { return a * inverso(b); }
    friend constexpr bool operator==(Zp, Zp) = default;
};
static_assert(Cuerpo<double> && Cuerpo<Zp<7>> && !Cuerpo<std::string>);

template <Cuerpo K>
class Polinomio {
    std::vector<K> c;                              // c[i] coeficiente de x^i
public:
    Polinomio(std::initializer_list<K> l) : c(l) {}
    K operator()(K x) const {                      // regla de Horner
        K r{0};
        for (auto it = c.rbegin(); it != c.rend(); ++it) r = r * x + *it;
        return r;
    }
    friend Polinomio operator*(const Polinomio& a, const Polinomio& b) {
        Polinomio r{};
        r.c.assign(a.c.size() + b.c.size() - 1, K{0});
        for (std::size_t i = 0; i < a.c.size(); ++i)
            for (std::size_t j = 0; j < b.c.size(); ++j) r.c[i + j] = r.c[i + j] + a.c[i] * b.c[j];
        return r;
    }
    std::size_t grado() const { return c.size() - 1; }
};

// Paquetes de parámetros y expresiones de pliegue.
template <typename... Ts>
auto suma(Ts... xs) { return (xs + ... + 0); }
template <typename... Ts>
constexpr bool todos_enteros = (std::is_integral_v<Ts> && ...);

// CRTP: interfaz estática que añade operadores a partir de uno.
template <typename D>
struct Comparable {
    friend bool operator>(const D& a, const D& b) { return b < a; }
    friend bool operator<=(const D& a, const D& b) { return !(b < a); }
};
struct Version : Comparable<Version> {
    int mayor, menor;
    Version(int a, int b) : mayor{a}, menor{b} {}
    friend bool operator<(const Version& a, const Version& b) {
        return a.mayor != b.mayor ? a.mayor < b.mayor : a.menor < b.menor;
    }
};

int main() {
    assert(maximo(3, 7) == 7 && maximo(2.5, 1.5) == 2.5);
    assert(std::string(maximo("pera", "manzana")) == "pera");

    constexpr VectorFijo<int, 3> a{{1, 2, 3}}, b{{4, 5, 6}};
    static_assert(a.producto_escalar(b) == 32);

    Polinomio<double> p{1, 1};                     // 1 + x
    auto q = p * p;                                // 1 + 2x + x^2
    assert(q.grado() == 2 && q(2.0) == 9.0);
    using F7 = Zp<7>;
    assert(F7{3} / F7{3} == F7{1} && F7{3} * inverso(F7{3}) == F7{1});
    Polinomio<F7> r{F7{1}, F7{0}, F7{1}};          // 1 + x^2 sobre F_7
    assert(r(F7{3}) == F7{3});                     // 1 + 9 = 10 = 3 mod 7

    assert(suma(1, 2, 3, 4) == 10 && suma() == 0);
    static_assert(todos_enteros<int, long, char> && !todos_enteros<int, double>);

    Version v1{1, 2}, v2{1, 10};
    assert(v2 > v1 && v1 <= v2 && !(v1 > v2));
    std::cout << "plantillas: todas las comprobaciones superadas\n";
}
