// Capítulo 13: simulación estocástica.
// Inversión (exponencial), Box-Muller, rechazo con densidad instrumental (tasa de
// aceptación 1/C), muestreo por importancia para P(X >= 4), y Euler-Maruyama y Milstein
// para dX = lambda X dt + mu X dW: orden fuerte ~1/2 y ~1 por ajuste log-log, y orden débil 1.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <random>
#include <vector>

double pendiente(const std::vector<double>& x, const std::vector<double>& y) {  // mínimos cuadrados
    double mx = 0, my = 0;
    for (std::size_t i = 0; i < x.size(); ++i) { mx += x[i]; my += y[i]; }
    mx /= double(x.size()); my /= double(x.size());
    double sxy = 0, sxx = 0;
    for (std::size_t i = 0; i < x.size(); ++i) { sxy += (x[i] - mx) * (y[i] - my); sxx += (x[i] - mx) * (x[i] - mx); }
    return sxy / sxx;
}

int main() {
    std::mt19937_64 gen(47);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    std::normal_distribution<double> N(0.0, 1.0);
    const int M = 400000;

    // Inversión: -log(U)/lambda ~ Exp(lambda).
    double se = 0;
    for (int r = 0; r < M; ++r) se += -std::log(1.0 - U(gen)) / 2.0;
    assert(std::abs(se / M - 0.5) < 0.004);

    // Box-Muller: media 0, varianza 1, incorreladas, E Y^4 = 3.
    double s1 = 0, s2 = 0, s12 = 0, s4 = 0;
    for (int r = 0; r < M; ++r) {
        const double u1 = 1.0 - U(gen), u2 = U(gen), rad = std::sqrt(-2 * std::log(u1));
        const double y1 = rad * std::cos(2 * std::numbers::pi * u2), y2 = rad * std::sin(2 * std::numbers::pi * u2);
        s1 += y1; s2 += y1 * y1; s12 += y1 * y2; s4 += y1 * y1 * y1 * y1;
    }
    assert(std::abs(s1 / M) < 0.01 && std::abs(s2 / M - 1) < 0.01 && std::abs(s12 / M) < 0.01 && std::abs(s4 / M - 3) < 0.05);

    // Rechazo: objetivo Beta(2,2), p(x) = 6x(1-x) <= C q(x) con q uniforme y C = 1,5.
    int intentos = 0, aceptados = 0;
    double sb = 0;
    while (aceptados < M) {
        ++intentos;
        const double y = U(gen);
        if (U(gen) <= 6 * y * (1 - y) / 1.5) { ++aceptados; sb += y * y; }
    }
    assert(std::abs(double(aceptados) / intentos - 1 / 1.5) < 0.004);
    assert(std::abs(sb / M - 0.3) < 0.002);  // E X^2 = 3/10 para Beta(2,2)

    // Importancia: P(X >= 4) con Z ~ N(4, 1) y peso g(z) = exp(4(2 - z)).
    const double exacta = 0.5 * std::erfc(4 / std::sqrt(2.0));
    double si = 0;
    for (int r = 0; r < M; ++r) { const double z = 4 + N(gen); if (z >= 4) si += std::exp(4 * (2 - z)); }
    assert(std::abs(si / M / exacta - 1) < 0.02);

    // Euler-Maruyama y Milstein: lambda = 2, mu = 1, X0 = 1, T = 1, trayectoria fina 2^-9.
    const double lam = 2, mu = 1;
    const int Nf = 512, caminos = 2000;
    std::vector<double> errEM(5, 0.0), errMil(5, 0.0);
    for (int c = 0; c < caminos; ++c) {
        std::vector<double> dW(Nf);
        double W = 0;
        for (auto& v : dW) { v = std::sqrt(1.0 / Nf) * N(gen); W += v; }
        const double exacto = std::exp((lam - 0.5 * mu * mu) + mu * W);
        for (int p = 0; p < 5; ++p) {
            const int R = 1 << p, L = Nf / R;
            const double Dt = double(R) / Nf;
            double xe = 1, xm = 1;
            for (int j = 0; j < L; ++j) {
                double inc = 0;
                for (int k = 0; k < R; ++k) inc += dW[j * R + k];
                xe += Dt * lam * xe + mu * xe * inc;
                xm += Dt * lam * xm + mu * xm * inc + 0.5 * mu * mu * xm * (inc * inc - Dt);
            }
            errEM[p] += std::abs(xe - exacto) / caminos;
            errMil[p] += std::abs(xm - exacto) / caminos;
        }
    }
    std::vector<double> lx, lyE, lyM;
    for (int p = 0; p < 5; ++p) { lx.push_back(std::log(double(1 << p) / Nf)); lyE.push_back(std::log(errEM[p])); lyM.push_back(std::log(errMil[p])); }
    const double qE = pendiente(lx, lyE), qM = pendiente(lx, lyM);
    assert(qE > 0.4 && qE < 0.65);
    assert(qM > 0.85 && qM < 1.15);

    // Orden débil de EM con mu = 0,1: |E X_L - e^lambda| ~ C Dt.
    std::vector<double> ld, lw;
    for (int p = 1; p <= 4; ++p) {
        const double Dt = std::ldexp(1.0, p - 9);
        const int L = int(std::lround(1 / Dt)), MM = 100000;
        double suma = 0;
        for (int c = 0; c < MM; ++c) {
            double x = 1;
            for (int j = 0; j < L; ++j) x += Dt * lam * x + 0.1 * x * std::sqrt(Dt) * N(gen);
            suma += x;
        }
        ld.push_back(std::log(Dt));
        lw.push_back(std::log(std::abs(suma / MM - std::exp(lam))));
    }
    const double qW = pendiente(ld, lw);
    assert(qW > 0.8 && qW < 1.2);
    std::printf("orden fuerte EM=%.3f Milstein=%.3f  orden debil EM=%.3f\n", qE, qM, qW);
    return 0;
}
