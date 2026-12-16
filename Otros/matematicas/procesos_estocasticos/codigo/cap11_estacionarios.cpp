// Capítulo 11: análisis espectral de procesos estacionarios.
// (1) La oscilación X(t) = A cos(wt) + B sin(wt), con A, B centradas, incorreladas y de
//     varianza 2s, es estacionaria con C(tau) = 2s cos(w tau): se comprueba por simulación.
// (2) La densidad espectral de C(n) = a^{|n|} es (1 - a^2) / (1 - 2a cos w + a^2) (salvo 2 pi):
//     la serie de Fourier se suma numéricamente.
// (3) Ergodicidad en media de un AR(1) estacionario: el promedio temporal tiende a la media.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <random>

int main() {
    std::mt19937_64 gen(41);
    const double s = 0.5, w = 2.0;
    std::normal_distribution<double> N(0.0, std::sqrt(2 * s));
    const int M = 400000;
    const double t1 = 0.3, t2 = 1.1;  // tau = 0,8 en dos instantes distintos
    double c1 = 0, c2 = 0;
    for (int r = 0; r < M; ++r) {
        const double A = N(gen), B = N(gen);
        auto X = [&](double t) { return A * std::cos(w * t) + B * std::sin(w * t); };
        c1 += X(t1) * X(t1 + 0.8);
        c2 += X(t2) * X(t2 + 0.8);
    }
    assert(std::abs(c1 / M - 2 * s * std::cos(w * 0.8)) < 0.01);
    assert(std::abs(c2 / M - 2 * s * std::cos(w * 0.8)) < 0.01);  // no depende de t

    const double a = 0.6;
    for (double om : {0.0, 0.7, 2.0, std::numbers::pi}) {
        double serie = 1;
        for (int n = 1; n < 200; ++n) serie += 2 * std::pow(a, n) * std::cos(om * n);
        assert(std::abs(serie - (1 - a * a) / (1 - 2 * a * std::cos(om) + a * a)) < 1e-12);
    }

    // AR(1): X_n = phi X_{n-1} + e_n con media mu: promedio temporal -> mu y C(1)/C(0) -> phi.
    const double phi = 0.8, mu = 3.0;
    std::normal_distribution<double> e(0.0, 1.0);
    double x = mu, suma = 0, s0 = 0, s1 = 0, prev = mu;
    const int n = 2000000;
    for (int k = 0; k < n; ++k) {
        x = mu + phi * (x - mu) + e(gen);
        suma += x;
        s0 += (x - mu) * (x - mu);
        s1 += (x - mu) * (prev - mu);
        prev = x;
    }
    assert(std::abs(suma / n - mu) < 0.02);
    assert(std::abs(s1 / s0 - phi) < 0.005);
    std::printf("C(0.8)=%.4f (2s cos=%.4f)  media temporal=%.4f\n", c1 / M, 2 * s * std::cos(w * 0.8), suma / n);
    return 0;
}
