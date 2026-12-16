// Capítulo 12: movimiento browniano, difusiones y procesos de Lévy.
// Principio de reflexión P(M(1) > a) = 2 P(B(1) > a), probabilidad de llegar a a antes
// que a -b con deriva, E tau_a = a / mu, la martingala exponencial (E M(t) = 1), la integral
// de Itô int W dW = (W^2 - T)/2 y la función característica de un proceso de Lévy saltos-difusión.
#include <cassert>
#include <cmath>
#include <complex>
#include <cstdio>
#include <random>

double Phi(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

int main() {
    std::mt19937_64 gen(43);
    std::normal_distribution<double> N(0.0, 1.0);

    // Reflexión: con paso fino el máximo discreto subestima ligeramente el continuo.
    const int pasos = 2000, M = 40000;
    const double a = 1.0, dt = 1.0 / pasos, sdt = std::sqrt(dt);
    int supera = 0;
    for (int r = 0; r < M; ++r) {
        double b = 0, mx = 0;
        for (int k = 0; k < pasos; ++k) { b += sdt * N(gen); if (b > mx) mx = b; }
        supera += (mx > a);
    }
    const double exacta = 2 * (1 - Phi(a));
    assert(double(supera) / M < exacta + 0.01 && double(supera) / M > exacta - 0.03);

    // Deriva mu = 0,5, varianza 1, a = 1, b = 1: P(tau_a < tau_-b) y E tau_a = a / mu.
    const double mu = 0.5, h = 1e-3, sh = std::sqrt(h);
    int arriba = 0;
    double sumaT = 0;
    const int M2 = 20000;
    for (int r = 0; r < M2; ++r) {
        double z = 0, t = 0;
        bool salio = false;
        while (z < 1.0) {
            z += mu * h + sh * N(gen);
            t += h;
            if (z <= -1.0 && !salio) { salio = true; }
        }
        sumaT += t;
        arriba += !salio;
    }
    const double pex = (std::exp(2 * mu * 1.0) - 1) / (std::exp(2 * mu * 1.0) - std::exp(-2 * mu * 1.0));
    assert(std::abs(double(arriba) / M2 - pex) < 0.03);  // sesgo de la vigilancia discreta
    assert(std::abs(sumaT / M2 - 1.0 / mu) < 0.08);

    // Martingala exponencial: E exp(theta Z(t) - (theta mu + theta^2/2) t) = 1.
    const double theta = 0.7, t = 2.0;
    double sumaMart = 0, sumaIto = 0;
    for (int r = 0; r < 200000; ++r) sumaMart += std::exp(theta * (mu * t + std::sqrt(t) * N(gen)) - (theta * mu + theta * theta / 2) * t);
    assert(std::abs(sumaMart / 200000 - 1.0) < 0.01);

    // Suma de Itô en una trayectoria fina: sum W(t_j)(W(t_{j+1}) - W(t_j)) ~ (W(T)^2 - T)/2.
    const int n = 1000000;
    double W = 0;
    for (int k = 0; k < n; ++k) { const double dW = std::sqrt(1.0 / n) * N(gen); sumaIto += W * dW; W += dW; }
    assert(std::abs(sumaIto - (W * W - 1.0) / 2) < 0.01);

    // Lévy X_t = a t + b V_t + c W_t con V Poisson compuesto de saltos N(0,1).
    const double la = 2.0, aa = 0.3, bb = 0.5, cc = 0.4, tt = 1.5, u = 1.2;
    std::poisson_distribution<int> P(la * tt);
    std::complex<double> fc = 0;
    const int M3 = 300000;
    for (int r = 0; r < M3; ++r) {
        const int k = P(gen);
        double v = 0;
        for (int i = 0; i < k; ++i) v += N(gen);
        const double x = aa * tt + bb * v + cc * std::sqrt(tt) * N(gen);
        fc += std::polar(1.0, u * x);
    }
    fc /= double(M3);
    const double phiY = std::exp(-bb * bb * u * u / 2);
    const std::complex<double> exacto =
        std::exp(tt * (std::complex<double>(0, u * aa) - cc * cc * u * u / 2 + la * (phiY - 1)));
    assert(std::abs(fc - exacto) < 0.006);
    std::printf("P(M>1)=%.4f (2(1-Phi)=%.4f)  P(arriba)=%.4f (%.4f)  E tau=%.3f\n", double(supera) / M, exacta,
                double(arriba) / M2, pex, sumaT / M2);
    return 0;
}
