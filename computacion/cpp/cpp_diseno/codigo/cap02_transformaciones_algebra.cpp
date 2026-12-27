// Capítulo 2: transformaciones y estructuras algebraicas (Stepanov--McJones, caps. 2, 3 y 5).
// Órbitas y algoritmo del punto de colisión (forma y estructura de la órbita),
// potenciación egipcia sobre cualquier operación asociativa, mcd por restas y de Stein.
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <functional>
#include <iostream>
#include <numeric>
#include <string>
#include <tuple>

// Punto de colisión (Floyd): avanza uno y dos pasos hasta coincidir o terminar.
template <typename T, typename F, typename P>
T punto_colision(const T& x, F f, P definido) {
    if (!definido(x)) return x;
    T lento = x, rapido = f(x);
    while (rapido != lento) {
        lento = f(lento);
        if (!definido(rapido)) return rapido;
        rapido = f(rapido);
        if (!definido(rapido)) return rapido;
        rapido = f(rapido);
    }
    return rapido;
}

// Estructura de una órbita cíclica o en forma de rho: (h, c) = (tamaño del mango, tamaño del ciclo).
template <typename T, typename F>
std::pair<int, int> estructura_orbita(const T& x, F f) {
    auto siempre = [](const T&) { return true; };
    T y = punto_colision(x, f, siempre);
    int c = 1;                                                  // tamaño del ciclo
    for (T z = f(y); z != y; z = f(z)) ++c;
    // Punto de conexión: avanzar a la vez desde x y desde f(y) hasta encontrarse;
    // el número de pasos es el tamaño del mango.
    T a = x, b = f(y);
    int h = 0;
    while (a != b) { a = f(a); b = f(b); ++h; }
    return {h, c};
}

// Potenciación egipcia: O(log n) aplicaciones de una operación asociativa.
template <typename T, typename Op>
T potencia(T a, std::uint64_t n, Op op) {           // n > 0
    while (!(n & 1)) { a = op(a, a); n >>= 1; }
    T r = a;
    n >>= 1;
    while (n) {
        a = op(a, a);
        if (n & 1) r = op(r, a);
        n >>= 1;
    }
    return r;
}

using M2 = std::array<std::uint64_t, 4>;           // matriz 2x2 por filas
M2 mult(const M2& a, const M2& b) {
    return {a[0] * b[0] + a[1] * b[2], a[0] * b[1] + a[1] * b[3], a[2] * b[0] + a[3] * b[2], a[2] * b[1] + a[3] * b[3]};
}

// MCD sustractivo (Euclides) y binario (Stein).
unsigned mcd_restas(unsigned a, unsigned b) {
    while (a != b) { if (a > b) a -= b; else b -= a; }
    return a;
}
unsigned mcd_stein(unsigned a, unsigned b) {
    if (a == 0) return b;
    if (b == 0) return a;
    int k = std::countr_zero(a | b);
    a >>= std::countr_zero(a);
    while (b) {
        b >>= std::countr_zero(b);
        if (a > b) std::swap(a, b);
        b -= a;
    }
    return a << k;
}

int main() {
    // Órbita en forma de rho: x -> x^2 + 1 mod 255 desde 0.
    auto f = [](unsigned x) { return (x * x + 1) % 255; };
    auto [h, c] = estructura_orbita(0u, f);
    // Comprobación por fuerza bruta.
    std::array<int, 255> visto{};
    visto.fill(-1);
    unsigned x = 0;
    int i = 0;
    while (visto[x] < 0) { visto[x] = i++; x = f(x); }
    assert(h == visto[x] && c == i - visto[x]);
    std::cout << "órbita de x^2+1 mod 255 desde 0: mango " << h << ", ciclo " << c << "\n";

    // Órbita terminal: Collatz (definida mientras x != 1).
    auto collatz = [](std::uint64_t n) { return n % 2 ? 3 * n + 1 : n / 2; };
    assert(punto_colision<std::uint64_t>(27, collatz, [](std::uint64_t n) { return n != 1; }) == 1);

    // Potencias: enteros, concatenación (monoide no conmutativo) y Fibonacci por matrices.
    assert(potencia<std::uint64_t>(3, 13, std::multiplies<>{}) == 1'594'323);
    assert(potencia<std::uint64_t>(7, 10, std::plus<>{}) == 70);
    assert(potencia(std::string("ab"), 3, std::plus<>{}) == "ababab");
    M2 fib = potencia(M2{1, 1, 1, 0}, 90, mult);
    assert(fib[1] == 2'880'067'194'370'816'120ULL);              // F(90)

    assert(mcd_restas(1071, 462) == 21 && mcd_stein(1071, 462) == 21);
    for (unsigned a = 1; a < 200; ++a)
        for (unsigned b = 1; b < 200; ++b) assert(mcd_restas(a, b) == mcd_stein(a, b) && mcd_stein(a, b) == std::gcd(a, b));
    std::cout << "transformaciones y álgebra: todas las comprobaciones superadas\n";
}
