// Capítulo 9: procesos de ramificación de Galton-Watson.
// Con descendencia Poisson(m): E Z_n = m^n, y la probabilidad de extinción es la menor
// raíz en [0, 1] de q = G(q) = e^{m(q - 1)}, obtenida iterando q_{n+1} = G(q_n)
// (q_n = P(Z_n = 0)) y comparada con la simulación.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

int main() {
    const double m = 1.5;
    double q = 0;
    for (int n = 0; n < 500; ++n) q = std::exp(m * (q - 1));
    assert(std::abs(q - std::exp(m * (q - 1))) < 1e-14 && q > 0 && q < 1);

    std::mt19937_64 gen(31);
    std::poisson_distribution<int> hijos(m);
    const int M = 100000;
    int extinciones = 0;
    double sumaZ5 = 0;
    for (int r = 0; r < M; ++r) {
        long long z = 1;
        for (int n = 1; n <= 60 && z > 0 && z < 500; ++n) {
            long long nuevo = 0;
            for (long long i = 0; i < z; ++i) nuevo += hijos(gen);
            z = nuevo;
            if (n == 5) sumaZ5 += double(z);
        }
        extinciones += (z == 0);  // con z >= 500 la extinción tiene probabilidad q^500 ~ 0
    }
    assert(std::abs(double(extinciones) / M - q) < 0.006);

    // E Z_5 = m^5 (sin truncar: se repite sin el corte de 500 individuos).
    sumaZ5 = 0;
    for (int r = 0; r < M; ++r) {
        long long z = 1;
        for (int n = 1; n <= 5; ++n) {
            long long nuevo = 0;
            for (long long i = 0; i < z; ++i) nuevo += hijos(gen);
            z = nuevo;
        }
        sumaZ5 += double(z);
    }
    assert(std::abs(sumaZ5 / M - std::pow(m, 5)) < 0.15);

    // Caso crítico m = 1: P(Z_n = 0) -> 1 (iteración de G).
    double qc = 0;
    for (int n = 0; n < 100000; ++n) qc = std::exp(qc - 1);
    assert(qc > 0.9999);
    std::printf("q=%.5f extincion simulada=%.5f  E Z5=%.3f (m^5=%.3f)\n", q, double(extinciones) / M, sumaZ5 / M,
                std::pow(m, 5));
    return 0;
}
