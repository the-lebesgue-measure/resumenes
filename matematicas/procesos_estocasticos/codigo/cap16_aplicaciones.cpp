// Capítulo 16: aplicaciones.
// (1) Reparación mínima: con vida de Rayleigh, N(tau) ~ Poisson(tau^2/theta^2); el intervalo
//     óptimo de renovación preventiva minimiza (c_p + c_m Lambda(tau)) / tau en theta sqrt(c_p/c_m).
// (2) Black-Scholes: precio de Monte Carlo bajo la medida neutral al riesgo contra la fórmula.
// (3) Modelo logístico estocástico: la media sigue la ecuación logística corregida por la varianza.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

double Phi(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

int main() {
    std::mt19937_64 gen(61);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    std::normal_distribution<double> N(0.0, 1.0);

    // (1) Fallos con intensidad lambda(t) = 2t/theta^2 por adelgazamiento de un Poisson homogéneo.
    const double theta = 100, tau = 150, lmax = 2 * tau / (theta * theta);
    double sN = 0, sN2 = 0;
    const int M = 200000;
    for (int r = 0; r < M; ++r) {
        double t = 0;
        int n = 0;
        while ((t += -std::log(1.0 - U(gen)) / lmax) <= tau)
            if (U(gen) < (2 * t / (theta * theta)) / lmax) ++n;
        sN += n; sN2 += double(n) * n;
    }
    const double Lam = tau * tau / (theta * theta), mN = sN / M;
    assert(std::abs(mN - Lam) < 0.02);
    assert(std::abs(sN2 / M - mN * mN - Lam) < 0.05);  // Poisson: media = varianza
    const double cp = 5, cm = 1;
    double mejor = 1e9, arg = 0;
    for (double s = 1; s < 1000; s += 0.01) {
        const double K = (cp + cm * s * s / (theta * theta)) / s;
        if (K < mejor) { mejor = K; arg = s; }
    }
    assert(std::abs(arg - theta * std::sqrt(cp / cm)) < 0.02);
    assert(std::abs(mejor - 2 * std::sqrt(cp * cm) / theta) < 1e-6);

    // (2) Opción de compra europea.
    const double x0 = 100, q = 105, r = 0.03, sigma = 0.25, T = 1.0;
    const double sp = (std::log(x0 / q) + (r + sigma * sigma / 2) * T) / (sigma * std::sqrt(T));
    const double sm = sp - sigma * std::sqrt(T);
    const double bs = x0 * Phi(sp) - q * std::exp(-r * T) * Phi(sm);
    double suma = 0, suma2 = 0;
    const int MC = 1000000;
    for (int k = 0; k < MC; ++k) {
        const double XT = x0 * std::exp((r - sigma * sigma / 2) * T + sigma * std::sqrt(T) * N(gen));
        const double pago = std::exp(-r * T) * std::max(XT - q, 0.0);
        suma += pago; suma2 += pago * pago;
    }
    const double precio = suma / MC, ee = std::sqrt((suma2 / MC - precio * precio) / MC);
    assert(std::abs(precio - bs) < 4 * ee);
    // Paridad compra-venta: C - V = x0 - q e^{-rT}.
    const double venta = q * std::exp(-r * T) * Phi(-sm) - x0 * Phi(-sp);
    assert(std::abs(bs - venta - (x0 - q * std::exp(-r * T))) < 1e-10);

    // (3) Logístico: nac(x) = l1 x (1 - x/N)_+, muer(x) = l2 x; d/dt E X = l1 E X(1 - E X/N) - l2 E X - (l1/N) Var X.
    const double l1 = 2, l2 = 1, Ncap = 50, t1 = 0.5;
    const int Mr = 100000;
    std::vector<double> X(Mr, 10.0);
    auto momento = [&](double& media, double& var) {
        double s = 0, s2 = 0;
        for (double v : X) { s += v; s2 += v * v; }
        media = s / Mr; var = s2 / Mr - media * media;
    };
    double m0, v0;
    momento(m0, v0);
    const double dt = 1e-3;  // pasos pequeños de la cadena (aproximación de Bernoulli de las tasas)
    for (double t = 0; t < t1 - 1e-12; t += dt) {
        for (double& v : X) {
            const double nac = l1 * v * std::max(0.0, 1 - v / Ncap), mue = l2 * v, u = U(gen);
            if (u < nac * dt) v += 1;
            else if (u < (nac + mue) * dt) v -= 1;
        }
    }
    double m1, v1;
    momento(m1, v1);
    // Integración de la EDO de la media con la varianza simulada aproximada linealmente.
    double me = 10;
    const int pasos = 500;
    for (int k = 0; k < pasos; ++k) {
        const double var = v0 + (v1 - v0) * (k + 0.5) / pasos;
        me += (t1 / pasos) * (l1 * me * (1 - me / Ncap) - l2 * me - l1 / Ncap * var);
    }
    assert(std::abs(m1 - me) < 0.1);
    std::printf("E N(tau)=%.4f (%.4f)  BS=%.4f MC=%.4f  E X(0.5)=%.3f EDO=%.3f\n", mN, Lam, bs, precio, m1, me);
    return 0;
}
