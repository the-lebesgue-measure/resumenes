// Capítulo 3: aritmética de ordenador.
// - Complemento a dos, desbordamiento y aritmética comprobada.
// - Épsilon de máquina, formatos IEEE 754, redondeo, FMA.
// - Cancelación catastrófica y raíces estables de la ecuación de segundo grado.
// - No asociatividad y orden de suma de una serie; suma compensada de Kahan.
#include <bit>
#include <cassert>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numbers>
#include <optional>
#include <utility>

// Suma de enteros con signo sin comportamiento indefinido (GCC/Clang).
std::optional<int> suma_comprobada(int a, int b) {
    int r;
    if (__builtin_add_overflow(a, b, &r)) return std::nullopt;
    return r;
}

// Épsilon calculado: menor potencia de 2 con 1 + eps != 1.
template <typename T>
T epsilon_calculado() {
    T e = 1;
    while (static_cast<T>(1) + e / 2 != static_cast<T>(1)) e /= 2;
    return e;
}

// Raíces de ax^2+bx+c evitando la cancelación (Eijkhout HPC, §3.5.2).
std::pair<double, double> raices_estables(double a, double b, double c) {
    double d = std::sqrt(b * b - 4 * a * c);
    double q = -0.5 * (b + std::copysign(d, b));
    return {q / a, c / q};
}
std::pair<double, double> raices_ingenuas(double a, double b, double c) {
    double d = std::sqrt(b * b - 4 * a * c);
    return {(-b - d) / (2 * a), (-b + d) / (2 * a)};
}

template <typename F>
float serie(F orden, int n) {
    float s = 0;
    for (int k = 0; k < n; ++k) s += 1.0f / (static_cast<float>(orden(k, n)) * static_cast<float>(orden(k, n)));
    return s;
}

float kahan(int n) {
    float s = 0, c = 0;
    for (int k = 1; k <= n; ++k) {
        float y = 1.0f / (static_cast<float>(k) * static_cast<float>(k)) - c;
        float t = s + y;
        c = (t - s) - y;     // lo que se perdió al sumar y
        s = t;
    }
    return s;
}

int main() {
    // 1. Enteros: complemento a dos.
    static_assert(static_cast<std::uint8_t>(-1) == 255);
    assert(std::bit_cast<std::uint32_t>(std::int32_t{-1}) == 0xFFFFFFFFu);
    assert(!suma_comprobada(std::numeric_limits<int>::max(), 1));
    assert(*suma_comprobada(2, 3) == 5);
    unsigned u = std::numeric_limits<unsigned>::max();
    assert(u + 1u == 0u);                         // sin signo: aritmética módulo 2^n, definida

    // 2. Épsilon de máquina: eps = 2^-t con t bits de mantisa tras el punto.
    assert(epsilon_calculado<float>() == std::numeric_limits<float>::epsilon());
    assert(epsilon_calculado<double>() == std::numeric_limits<double>::epsilon());
    assert(std::numeric_limits<double>::epsilon() == std::ldexp(1.0, -52));
    static_assert(std::numeric_limits<double>::digits == 53);
    // Distancia entre 1 y el siguiente doble.
    assert(std::nextafter(1.0, 2.0) - 1.0 == std::numeric_limits<double>::epsilon());
    // Descomposición: x = m * 2^e con m en [0.5, 1).
    int e;
    double m = std::frexp(48.0, &e);
    assert(m == 0.75 && e == 6);

    // 3. Excepciones IEEE: no lanzan, producen inf/NaN e indicadores.
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile double cero = 0.0;
    double inf = 1.0 / cero;
    assert(std::isinf(inf) && std::fetestexcept(FE_DIVBYZERO));
    double nan = cero / cero;
    assert(std::isnan(nan) && nan != nan);

    // 4. FMA: un solo redondeo.
    double a = 1.0 + std::ldexp(1.0, -30), b = 1.0 - std::ldexp(1.0, -30);
    double exacto_menos_uno = std::fma(a, b, -1.0);           // = -2^-60 exacto
    assert(exacto_menos_uno == -std::ldexp(1.0, -60));
    volatile double prod = a * b;                               // se redondea a 1
    assert(prod - 1.0 == 0.0);

    // 5. Cancelación: x^2 - 1e8 x + 1 = 0, raíz pequeña ~ 1e-8.
    auto [g1, p1] = raices_estables(1, -1e8, 1);
    auto [g2, p2] = raices_ingenuas(1, -1e8, 1);
    (void)g1; (void)g2;
    double grande = std::max(p1, g1), pequena = std::min(p1, g1);
    double pequena_ingenua = std::min(p2, g2);
    double rel_estable = std::abs(pequena - 1e-8) / 1e-8;
    double rel_ingenua = std::abs(pequena_ingenua - 1e-8) / 1e-8;
    assert(std::abs(grande - 1e8) / 1e8 < 1e-15);
    assert(rel_estable < 1e-15 && rel_ingenua > 1e-3);
    std::cout << "raíz pequeña: estable err rel " << rel_estable << ", ingenua " << rel_ingenua << "\n";

    // 6. No asociatividad.
    double x = 1e16, y = -1e16, z = 1.0;
    assert((x + y) + z == 1.0 && x + (y + z) == 0.0);

    // 7. Orden de suma de sum 1/k^2 en precisión simple (Eijkhout HPC, §3.6.3).
    const int n = 1 << 20;
    const float limite = static_cast<float>(std::numbers::pi * std::numbers::pi / 6.0);
    float creciente = serie([](int k, int) { return k + 1; }, n);         // términos grandes primero
    float decreciente = serie([](int k, int N) { return N - k; }, n);     // pequeños primero
    float compensada = kahan(n);
    float cola = 1.0f / n;                                                  // sum_{k>n} 1/k^2 ~ 1/n
    std::cout << "sum 1/k^2: grandes primero " << creciente << ", pequeños primero " << decreciente
              << ", Kahan " << compensada << ", límite-cola " << limite - cola << "\n";
    assert(std::abs(decreciente - (limite - cola)) < std::abs(creciente - (limite - cola)));
    assert(std::abs(compensada - (limite - cola)) <= 2 * std::numeric_limits<float>::epsilon());
}
