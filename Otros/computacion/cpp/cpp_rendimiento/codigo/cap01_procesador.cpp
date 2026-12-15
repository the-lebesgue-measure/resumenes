// Capítulo 1: el procesador.
// - Cadenas de dependencia: suma con uno y con cuatro acumuladores.
// - Predicción de saltos: suma condicional con datos aleatorios y ordenados, con y sin salto.
// - Simulador del contador saturante de 2 bits y del predictor adaptativo de dos niveles (Fog, §3.1).
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

template <typename F>
double milisegundos(F&& f) {
    auto t0 = std::chrono::steady_clock::now();
    f();
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

double suma1(const std::vector<double>& x) {
    double s = 0;
    for (double v : x) s += v;           // una sola cadena de dependencia
    return s;
}

double suma4(const std::vector<double>& x) {
    double s0 = 0, s1 = 0, s2 = 0, s3 = 0;
    std::size_t i = 0, n = x.size();
    for (; i + 4 <= n; i += 4) {          // cuatro cadenas independientes
        s0 += x[i]; s1 += x[i + 1]; s2 += x[i + 2]; s3 += x[i + 3];
    }
    for (; i < n; ++i) s0 += x[i];
    return (s0 + s1) + (s2 + s3);
}

long long suma_con_salto(const std::vector<int>& v, int t) {
    long long s = 0;
    for (int x : v)
        if (x > t) s += x;
    return s;
}

long long suma_sin_salto(const std::vector<int>& v, int t) {
    long long s = 0;
    for (int x : v) s += static_cast<long long>(x > t) * x;
    return s;
}

// Contador saturante de 2 bits: estados 0..3, predice "tomado" si estado >= 2.
struct Contador2 {
    int estado = 0;
    bool predice() const { return estado >= 2; }
    void actualiza(bool tomado) {
        if (tomado && estado < 3) ++estado;
        if (!tomado && estado > 0) --estado;
    }
};

// Predictor adaptativo de dos niveles con historia de n bits.
class PredictorDosNiveles {
    unsigned n, historia = 0;
    std::vector<Contador2> tabla;
public:
    explicit PredictorDosNiveles(unsigned bits) : n{bits}, tabla(1u << bits) {}
    bool predice() const { return tabla[historia].predice(); }
    void actualiza(bool tomado) {
        tabla[historia].actualiza(tomado);
        historia = ((historia << 1) | (tomado ? 1u : 0u)) & ((1u << n) - 1);
    }
};

// Fallos de predicción en las últimas repeticiones de un patrón periódico.
template <typename Predictor>
int fallos_en_regimen(Predictor p, const std::string& patron, int repeticiones) {
    int fallos = 0;
    for (int r = 0; r < repeticiones; ++r)
        for (char c : patron) {
            bool tomado = (c == '1');
            if (r >= repeticiones - 5 && p.predice() != tomado) ++fallos;
            p.actualiza(tomado);
        }
    return fallos;
}

int main() {
    // 1. Cadenas de dependencia.
    std::vector<double> x(1 << 22);
    std::iota(x.begin(), x.end(), 0.0);
    double r1 = 0, r4 = 0;
    double t1 = milisegundos([&] { r1 = suma1(x); });
    double t4 = milisegundos([&] { r4 = suma4(x); });
    assert(r1 == r4);  // enteros representables exactamente: mismo resultado
    std::cout << "suma con 1 acumulador: " << t1 << " ms; con 4: " << t4 << " ms\n";

    // 2. Predicción de saltos.
    std::vector<int> v(1 << 22);
    std::mt19937 gen(42);
    std::uniform_int_distribution<int> d(0, 255);
    for (int& e : v) e = d(gen);
    long long a = 0, b = 0;
    double ta = milisegundos([&] { a = suma_con_salto(v, 128); });
    double tb = milisegundos([&] { b = suma_sin_salto(v, 128); });
    assert(a == b);
    std::sort(v.begin(), v.end());
    long long c = 0;
    double tc = milisegundos([&] { c = suma_con_salto(v, 128); });
    assert(a == c);
    std::cout << "con salto (aleatorio): " << ta << " ms; sin salto: " << tb
              << " ms; con salto (ordenado): " << tc << " ms\n";

    // 3. Predictores (Fog, §3.1).
    // El contador simple falla la mitad de las veces en un salto alterno.
    assert(fallos_en_regimen(Contador2{}, "01", 50) >= 5);
    // Con historia de 2 bits: periodo <= n+1 = 3 o subsucesiones distintas -> perfecto.
    assert(fallos_en_regimen(PredictorDosNiveles(2), "01", 50) == 0);
    assert(fallos_en_regimen(PredictorDosNiveles(2), "0011", 50) == 0);
    // 0001: la historia 00 va seguida de 0 y de 1 -> no se predice perfectamente.
    assert(fallos_en_regimen(PredictorDosNiveles(2), "0001", 50) > 0);
    // Con n = 4, el patrón 000011 (subsucesiones de 4 bits distintas) sí.
    assert(fallos_en_regimen(PredictorDosNiveles(4), "000011", 50) == 0);
    assert(fallos_en_regimen(PredictorDosNiveles(4), "000001", 50) > 0);
    std::cout << "predictores: comportamiento de Fog §3.1 reproducido\n";
}
