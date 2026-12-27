// Capítulo 1: procesos estocásticos, filtraciones y tiempos de parada.
// Paseo aleatorio simple: media y varianza de las leyes marginales, covarianza
// Cov(S_m, S_n) = min(m, n) (4pq) y la identidad de Wald E[S_tau] = (p - q) E[tau]
// para el tiempo de parada tau = primera llegada a a o a -b.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    std::mt19937_64 gen(20261216);
    std::bernoulli_distribution moneda(0.6);
    const double p = 0.6, q = 0.4;

    // Leyes finito-dimensionales: media, varianza y covarianza.
    const int M = 200000, n1 = 10, n2 = 25;
    double s1 = 0, s2 = 0, s11 = 0, s22 = 0, s12 = 0;
    for (int r = 0; r < M; ++r) {
        int s = 0, a = 0;
        for (int k = 1; k <= n2; ++k) {
            s += moneda(gen) ? 1 : -1;
            if (k == n1) a = s;
        }
        s1 += a; s2 += s; s11 += double(a) * a; s22 += double(s) * s; s12 += double(a) * s;
    }
    const double m1 = s1 / M, m2 = s2 / M;
    const double v1 = s11 / M - m1 * m1, v2 = s22 / M - m2 * m2, c12 = s12 / M - m1 * m2;
    assert(std::abs(m1 - n1 * (p - q)) < 0.05);
    assert(std::abs(m2 - n2 * (p - q)) < 0.08);
    assert(std::abs(v1 - n1 * 4 * p * q) < 0.15);
    assert(std::abs(v2 - n2 * 4 * p * q) < 0.3);
    assert(std::abs(c12 - std::min(n1, n2) * 4 * p * q) < 0.2);  // incrementos independientes

    // Tiempo de parada tau = inf{n : S_n = a o S_n = -b} y Wald.
    const int a = 5, b = 3;
    double sumS = 0, sumT = 0;
    for (int r = 0; r < M; ++r) {
        int s = 0, t = 0;
        while (s < a && s > -b) { s += moneda(gen) ? 1 : -1; ++t; }
        sumS += s; sumT += t;
    }
    const double ES = sumS / M, ET = sumT / M;
    assert(std::abs(ES - (p - q) * ET) < 0.05);
    std::printf("E[S_tau]=%.4f  (p-q)E[tau]=%.4f\n", ES, (p - q) * ET);
    return 0;
}
