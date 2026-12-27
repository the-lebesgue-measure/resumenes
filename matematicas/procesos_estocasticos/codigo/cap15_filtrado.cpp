// Capítulo 15: filtrado y suavizado bayesianos.
// Paseo aleatorio gaussiano x_k = x_{k-1} + q, y_k = x_k + r. El filtro de Kalman y el
// suavizador RTS se comparan con la posterior gaussiana exacta calculada en bloque
// (sistema tridiagonal de la matriz de precisión), y el filtro de partículas bootstrap
// con la media del filtro de Kalman.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    std::mt19937_64 gen(59);
    std::normal_distribution<double> N(0.0, 1.0);
    const double Q = 1.0, R = 1.0, m0 = 0.0, P0 = 1.0;
    const int T = 50;
    std::vector<double> x(T + 1), y(T + 1);
    x[0] = m0 + std::sqrt(P0) * N(gen);
    for (int k = 1; k <= T; ++k) { x[k] = x[k - 1] + std::sqrt(Q) * N(gen); y[k] = x[k] + std::sqrt(R) * N(gen); }

    // Filtro de Kalman.
    std::vector<double> m(T + 1), P(T + 1), mp(T + 1), Pp(T + 1);
    m[0] = m0; P[0] = P0;
    for (int k = 1; k <= T; ++k) {
        mp[k] = m[k - 1]; Pp[k] = P[k - 1] + Q;
        const double S = Pp[k] + R, K = Pp[k] / S;
        m[k] = mp[k] + K * (y[k] - mp[k]);
        P[k] = Pp[k] - K * S * K;
    }
    // Suavizador RTS.
    std::vector<double> ms(T + 1), Ps(T + 1);
    ms[T] = m[T]; Ps[T] = P[T];
    for (int k = T - 1; k >= 0; --k) {
        const double G = P[k] / Pp[k + 1];
        ms[k] = m[k] + G * (ms[k + 1] - mp[k + 1]);
        Ps[k] = P[k] + G * G * (Ps[k + 1] - Pp[k + 1]);
    }

    // Posterior exacta de x_{0:T}: precisión tridiagonal A y vector b; media = A^{-1} b
    // (algoritmo de Thomas) y varianzas marginales por la inversa (pequeña: Gauss-Jordan).
    const int n = T + 1;
    std::vector<std::vector<double>> A(n, std::vector<double>(n, 0.0));
    std::vector<double> b(n, 0.0);
    A[0][0] += 1 / P0; b[0] += m0 / P0;
    for (int k = 1; k <= T; ++k) {
        A[k][k] += 1 / Q; A[k - 1][k - 1] += 1 / Q; A[k][k - 1] -= 1 / Q; A[k - 1][k] -= 1 / Q;
        A[k][k] += 1 / R; b[k] += y[k] / R;
    }
    std::vector<std::vector<double>> Inv(n, std::vector<double>(n, 0.0));
    for (int i = 0; i < n; ++i) Inv[i][i] = 1;
    for (int c = 0; c < n; ++c) {  // Gauss-Jordan (A es definida positiva: sin pivoteo)
        const double piv = A[c][c];
        for (int j = 0; j < n; ++j) { A[c][j] /= piv; Inv[c][j] /= piv; }
        for (int r = 0; r < n; ++r)
            if (r != c && A[r][c] != 0) {
                const double f = A[r][c];
                for (int j = 0; j < n; ++j) { A[r][j] -= f * A[c][j]; Inv[r][j] -= f * Inv[c][j]; }
            }
    }
    for (int k = 0; k <= T; ++k) {
        double media = 0;
        for (int j = 0; j < n; ++j) media += Inv[k][j] * b[j];
        assert(std::abs(media - ms[k]) < 1e-9);         // RTS = media posterior exacta
        assert(std::abs(Inv[k][k] - Ps[k]) < 1e-9);      // y su varianza
        assert(Ps[k] <= P[k] + 1e-12);                   // el suavizador no es peor que el filtro
    }
    // Para k = T el filtro coincide con la posterior con todos los datos.
    assert(std::abs(m[T] - ms[T]) < 1e-12);

    // Filtro bootstrap con remuestreo sistemático en cada paso.
    const int Np = 20000;
    std::uniform_real_distribution<double> U(0.0, 1.0);
    std::vector<double> part(Np), w(Np), nuevo(Np);
    for (auto& p : part) p = m0 + std::sqrt(P0) * N(gen);
    double errMax = 0;
    for (int k = 1; k <= T; ++k) {
        double suma = 0;
        for (int i = 0; i < Np; ++i) {
            part[i] += std::sqrt(Q) * N(gen);
            w[i] = std::exp(-(y[k] - part[i]) * (y[k] - part[i]) / (2 * R));
            suma += w[i];
        }
        double media = 0;
        for (int i = 0; i < Np; ++i) { w[i] /= suma; media += w[i] * part[i]; }
        errMax = std::max(errMax, std::abs(media - m[k]));
        const double u0 = U(gen) / Np;
        double acum = w[0];
        int j = 0;
        for (int i = 0; i < Np; ++i) {
            const double u = u0 + double(i) / Np;
            while (acum < u && j < Np - 1) acum += w[++j];
            nuevo[i] = part[j];
        }
        part.swap(nuevo);
    }
    assert(errMax < 0.1);
    std::printf("P_T=%.5f  max|PF - Kalman|=%.4f\n", P[T], errMax);
    return 0;
}
