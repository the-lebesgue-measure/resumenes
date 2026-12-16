// Capítulo 14: Monte Carlo por cadenas de Markov.
// (1) Metropolis-Hastings con propuesta no simétrica para una ley en {0,...,5} conocida
//     salvo constante: equilibrio detallado de la matriz y frecuencias simuladas.
// (2) Gibbs para el modelo de Ising en una malla 3x3 con condiciones libres: E(magnetización^2)
//     contra la enumeración exacta de las 512 configuraciones.
// (3) Propp-Wilson (acoplamiento desde el pasado) para la cadena escalera: muestras exactas
//     de la ley invariante uniforme.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    std::mt19937_64 gen(53);
    std::uniform_real_distribution<double> U(0.0, 1.0);

    // (1) h(i) = (i + 1)^2, propuesta q(i, j) con preferencia hacia arriba.
    const int S = 6;
    std::vector<double> h(S);
    for (int i = 0; i < S; ++i) h[i] = (i + 1) * (i + 1);
    auto q = [&](int i, int j) { return (j == (i + 1) % S) ? 0.7 : (j == (i + S - 1) % S ? 0.3 : 0.0); };
    std::vector<std::vector<double>> P(S, std::vector<double>(S, 0.0));
    for (int i = 0; i < S; ++i) {
        double fuera = 0;
        for (int j = 0; j < S; ++j)
            if (j != i && q(i, j) > 0) { P[i][j] = q(i, j) * std::min(1.0, h[j] * q(j, i) / (h[i] * q(i, j))); fuera += P[i][j]; }
        P[i][i] = 1 - fuera;
    }
    double z = 0;
    for (double v : h) z += v;
    for (int i = 0; i < S; ++i)
        for (int j = 0; j < S; ++j) assert(std::abs(h[i] / z * P[i][j] - h[j] / z * P[j][i]) < 1e-15);
    std::vector<double> frec(S, 0.0);
    int x = 0;
    const int pasos = 3000000;
    for (int k = 0; k < pasos; ++k) {
        const int y = (U(gen) < 0.7) ? (x + 1) % S : (x + S - 1) % S;
        if (U(gen) < h[y] * q(y, x) / (h[x] * q(x, y))) x = y;
        frec[x] += 1.0 / pasos;
    }
    for (int i = 0; i < S; ++i) assert(std::abs(frec[i] - h[i] / z) < 0.004);

    // (2) Ising 3x3, energía V(x) = -J sum_{i~j} x_i x_j, J = 0,4, eta ~ e^{-V}.
    const int L = 3, n = L * L;
    const double J = 0.4;
    auto vecinos = [&](int i) {
        std::vector<int> v;
        const int f = i / L, c = i % L;
        if (f > 0) v.push_back(i - L);
        if (f < L - 1) v.push_back(i + L);
        if (c > 0) v.push_back(i - 1);
        if (c < L - 1) v.push_back(i + 1);
        return v;
    };
    double zz = 0, m2 = 0;
    for (int conf = 0; conf < (1 << n); ++conf) {
        double e = 0, mag = 0;
        for (int i = 0; i < n; ++i) {
            const int si = (conf >> i & 1) ? 1 : -1;
            mag += si;
            for (int j : vecinos(i)) if (j > i) e += J * si * ((conf >> j & 1) ? 1 : -1);
        }
        zz += std::exp(e); m2 += mag * mag * std::exp(e);
    }
    const double m2exacta = m2 / zz;
    std::vector<int> s(n, 1);
    double m2gibbs = 0;
    const int barridos = 300000;
    for (int b = 0; b < barridos; ++b) {
        for (int i = 0; i < n; ++i) {
            double campo = 0;
            for (int j : vecinos(i)) campo += s[j];
            const double pmas = 1 / (1 + std::exp(-2 * J * campo));  // L(+1 | resto)
            s[i] = (U(gen) < pmas) ? 1 : -1;
        }
        double mag = 0;
        for (int v : s) mag += v;
        m2gibbs += mag * mag / barridos;
    }
    assert(std::abs(m2gibbs / m2exacta - 1) < 0.03);

    // (3) Propp-Wilson para la escalera en {1,...,d}: F = F- o F+ con probabilidad 1/2.
    const int d = 5, muestras = 100000;
    std::vector<double> fr(d + 1, 0.0);
    for (int r = 0; r < muestras; ++r) {
        std::vector<double> us;  // las uniformes del pasado se reutilizan
        int T = 1;
        while (true) {
            while (int(us.size()) < T) us.push_back(U(gen));
            int lo = 1, hi = d;
            for (int k = T - 1; k >= 0; --k) {  // de -T a 0, con la misma aleatoriedad
                const bool sube = us[k] >= 0.5;
                lo = sube ? std::min(lo + 1, d) : std::max(lo - 1, 1);
                hi = sube ? std::min(hi + 1, d) : std::max(hi - 1, 1);
            }
            if (lo == hi) { fr[lo] += 1.0 / muestras; break; }
            T *= 2;
        }
    }
    for (int i = 1; i <= d; ++i) assert(std::abs(fr[i] - 1.0 / d) < 0.006);
    std::printf("MH ok; Ising E m^2: Gibbs %.4f exacta %.4f; CFTP uniforme ok\n", m2gibbs, m2exacta);
    return 0;
}
