// Capítulo 1: fundamentos.
// Tipos fundamentales, literales, auto, ámbito y duración, operadores, conversiones,
// operadores de bits, comparación de coma flotante, condicionales y bucles.
#include <bit>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string_view>
#include <type_traits>
#include <utility>

int contador_estatico() {
    static int llamadas = 0;    // duración estática: se inicializa una vez y persiste
    return ++llamadas;
}

bool casi_iguales(double a, double b, double rel = 1e-12, double abs = 1e-300) {
    return std::abs(a - b) <= std::max(abs, rel * std::max(std::abs(a), std::abs(b)));
}

int main() {
    // Tipos y tamaños garantizados.
    static_assert(sizeof(char) == 1 && CHAR_BIT == 8);
    static_assert(sizeof(int) >= 2 && sizeof(long long) >= 8);
    static_assert(std::is_same_v<std::int32_t, decltype(std::int32_t{})>);

    // Literales.
    auto a = 42;          // int
    auto b = 42u;         // unsigned
    auto c = 42ll;        // long long
    auto d = 0x2A;        // hexadecimal
    auto e = 0b101010;    // binario
    auto f = 1'000'000;   // separador de dígitos
    auto g = 2.5f;        // float
    static_assert(std::is_same_v<decltype(b), unsigned> && std::is_same_v<decltype(c), long long>);
    static_assert(std::is_same_v<decltype(g), float>);
    assert(a == d && d == e && f == 1000000);

    // Inicialización con llaves: prohíbe conversiones que estrechan.
    int x{7};
    // int y{7.5};        // error: estrechamiento
    double z = x / 2;     // división entera: 3
    double w = x / 2.0;   // 3.5
    assert(z == 3.0 && w == 3.5);
    assert(-7 / 2 == -3 && -7 % 2 == -1);   // la división entera trunca hacia cero

    // Conversiones aritméticas habituales: int con unsigned -> unsigned.
    assert(static_cast<unsigned>(-1) == UINT_MAX);   // -1 < 0u compararía UINT_MAX con 0
    assert(std::cmp_less(-1, 0u));   // comparación segura entre signos (C++20)

    // Ámbito y duración.
    contador_estatico();
    contador_estatico();
    assert(contador_estatico() == 3);
    int sombra = 1;
    {
        int sombra = 2;   // oculta a la exterior dentro de este bloque
        assert(sombra == 2);
    }
    assert(sombra == 1);

    // Operadores de bits.
    unsigned m = 0b1100;
    assert((m & 0b1010) == 0b1000 && (m | 0b0011) == 0b1111 && (m ^ 0b0100) == 0b1000);
    assert((1u << 4) == 16u && (m >> 2) == 3u);
    assert(std::popcount(0xFFu) == 8 && std::has_single_bit(64u) && std::bit_width(5u) == 3);

    // Evaluación en cortocircuito.
    int* p = nullptr;
    assert(!(p && *p == 0));   // *p no se evalúa

    // Comparación de coma flotante: nunca con == tras operar.
    double s = 0.1 + 0.2;
    assert(s != 0.3);
    assert(casi_iguales(s, 0.3));

    // Condicionales: if con inicializador y switch.
    if (int r = 10 % 3; r == 1) assert(true); else assert(false);
    auto dia = [](int n) {
        switch (n) {
            case 6: case 7: return "fin de semana";
            default: return "laborable";
        }
    };
    assert(std::string_view(dia(6)) == "fin de semana");

    // Bucles.
    int suma = 0;
    for (int i = 1; i <= 100; ++i) suma += i;
    assert(suma == 5050);
    int n = 27, pasos = 0;                 // Collatz con while
    while (n != 1) { n = (n % 2 == 0) ? n / 2 : 3 * n + 1; ++pasos; }
    assert(pasos == 111);
    int arr[] = {3, 1, 4, 1, 5};
    int maximo = std::numeric_limits<int>::min();
    for (int v : arr) maximo = std::max(maximo, v);   // bucle por rango
    assert(maximo == 5);
    std::cout << "fundamentos: todas las comprobaciones superadas\n";
}
