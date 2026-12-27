// Capítulo 8: teoría de colas.
// Cola M/M/1 simulada con la recursión de Lindley: tiempo medio en el sistema
// W = 1/(mu - lambda), número medio L = rho/(1 - rho) y ley de Little L = lambda W.
// Cola M/D/1: espera media en cola de Pollaczek-Khinchine W_q = lambda E S^2 / (2(1 - rho)).
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    std::mt19937_64 gen(29);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    auto expo = [&](double tasa) { return -std::log(1.0 - U(gen)) / tasa; };

    const double lambda = 0.8, mu = 1.0, rho = lambda / mu;
    const int n = 3000000;
    // Lindley: D_{k+1} = max(0, D_k + S_k - A_{k+1}), espera en cola.
    double d = 0, sumaW = 0, llegada = 0;
    std::vector<double> salidas;  // para medir L como integral del número en el sistema
    std::vector<double> llegadas;
    llegadas.reserve(n); salidas.reserve(n);
    for (int k = 0; k < n; ++k) {
        const double s = expo(mu);
        llegadas.push_back(llegada);
        salidas.push_back(llegada + d + s);
        sumaW += d + s;
        const double a = expo(lambda);
        llegada += a;
        d = std::max(0.0, d + s - a);
    }
    const double W = sumaW / n;
    assert(std::abs(W - 1 / (mu - lambda)) < 0.1);
    // L = (1/T) int_0^T N(t) dt = suma de los tiempos de estancia / T.
    const double T = salidas.back();
    const double L = sumaW / T;
    assert(std::abs(L - rho / (1 - rho)) < 0.1);
    assert(std::abs(L - lambda * W) < 0.05);  // Little, con lambda estimada = n / T

    // M/D/1 con servicio constante 1 y lambda = 0,7: W_q = 0,7 / (2 * 0,3).
    const double l2 = 0.7;
    d = 0;
    double sumaWq = 0;
    for (int k = 0; k < n; ++k) {
        sumaWq += d;
        const double a = expo(l2);
        d = std::max(0.0, d + 1.0 - a);
    }
    const double Wq = sumaWq / n, pk = l2 * 1.0 / (2 * (1 - l2));
    assert(std::abs(Wq - pk) < 0.04);
    std::printf("M/M/1: W=%.3f L=%.3f lambda W=%.3f   M/D/1: Wq=%.3f (P-K %.3f)\n", W, L, lambda * W, Wq, pk);
    return 0;
}
