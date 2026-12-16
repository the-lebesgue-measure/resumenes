// Capítulo 10: martingalas en tiempo discreto.
// Parada opcional en la ruina del jugador: con el paseo simétrico, S_n y S_n^2 - n son
// martingalas, de donde P(llegar a a antes que a -b) = b/(a+b) y E tau = ab; con p != q,
// (q/p)^{S_n} es martingala y da la probabilidad de ruina.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

int main() {
    std::mt19937_64 gen(37);
    const int a = 4, b = 6, M = 300000;

    std::bernoulli_distribution justa(0.5);
    double arriba = 0, sumaT = 0, sumaM = 0;
    for (int r = 0; r < M; ++r) {
        int s = 0, t = 0;
        while (s < a && s > -b) { s += justa(gen) ? 1 : -1; ++t; }
        arriba += (s == a); sumaT += t;
        sumaM += double(s) * s - t;  // martingala S^2 - n parada
    }
    assert(std::abs(arriba / M - double(b) / (a + b)) < 0.004);
    assert(std::abs(sumaT / M - a * b) < 0.2);
    assert(std::abs(sumaM / M) < 0.2);  // E[S_tau^2 - tau] = 0

    const double p = 0.47, q = 1 - p, r = q / p;
    std::bernoulli_distribution sesgada(p);
    double arribaS = 0, sumaExp = 0;
    for (int k = 0; k < M; ++k) {
        int s = 0;
        while (s < a && s > -b) s += sesgada(gen) ? 1 : -1;
        arribaS += (s == a);
        sumaExp += std::pow(r, s);
    }
    // E (q/p)^{S_tau} = 1  =>  P(arriba) = (1 - r^{-b}) / (r^a - r^{-b}).
    const double exacta = (1 - std::pow(r, -b)) / (std::pow(r, a) - std::pow(r, -b));
    assert(std::abs(sumaExp / M - 1.0) < 0.01);
    assert(std::abs(arribaS / M - exacta) < 0.004);
    std::printf("P(arriba)=%.4f (b/(a+b)=%.4f)  E tau=%.3f  sesgada: %.4f (exacta %.4f)\n", arriba / M,
                double(b) / (a + b), sumaT / M, arribaS / M, exacta);
    return 0;
}
