// Capítulo 7: cadenas de Markov en tiempo continuo.
// Cadena de nacimiento y muerte en {0,...,4} con generador Q: se simula con tiempos de
// permanencia exponenciales y la cadena de saltos, se compara la fracción de tiempo en cada
// estado con la distribución estacionaria pi Q = 0, y P(t) = e^{tQ} (por uniformización)
// con la frecuencia simulada de X(t) = j.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    const int N = 5;
    std::vector<double> nac = {2.0, 1.5, 1.0, 0.5, 0.0}, mue = {0.0, 1.0, 1.0, 1.5, 2.0};
    std::vector<std::vector<double>> Q(N, std::vector<double>(N, 0.0));
    for (int i = 0; i < N; ++i) {
        if (i + 1 < N) Q[i][i + 1] = nac[i];
        if (i > 0) Q[i][i - 1] = mue[i];
        Q[i][i] = -(nac[i] + mue[i]);
    }
    // Distribución estacionaria: pi_{i+1} = pi_i nac_i / mue_{i+1}.
    std::vector<double> pi(N, 1.0);
    for (int i = 0; i + 1 < N; ++i) pi[i + 1] = pi[i] * nac[i] / mue[i + 1];
    double z = 0;
    for (double v : pi) z += v;
    for (double& v : pi) v /= z;
    for (int j = 0; j < N; ++j) {
        double s = 0;
        for (int i = 0; i < N; ++i) s += pi[i] * Q[i][j];
        assert(std::abs(s) < 1e-14);
    }

    // P(t) = sum_k e^{-g t} (g t)^k / k! R^k con R = I + Q / g (uniformización).
    const double g = 4.0, t = 1.2;
    std::vector<std::vector<double>> R(N, std::vector<double>(N, 0.0)), Pt(N, std::vector<double>(N, 0.0));
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) R[i][j] = (i == j) + Q[i][j] / g;
    std::vector<double> fila(N, 0.0), acum(N, 0.0);
    fila[0] = 1;  // fila del estado inicial 0
    double peso = std::exp(-g * t);
    for (int k = 0; k < 80; ++k) {
        for (int j = 0; j < N; ++j) acum[j] += peso * fila[j];
        std::vector<double> nueva(N, 0.0);
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j) nueva[j] += fila[i] * R[i][j];
        fila = nueva;
        peso *= g * t / (k + 1);
    }

    std::mt19937_64 gen(23);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    auto salto = [&](int x) {
        return (U(gen) * (nac[x] + mue[x]) < nac[x]) ? x + 1 : x - 1;
    };
    const int M = 200000;
    std::vector<double> frec(N, 0.0);
    for (int r = 0; r < M; ++r) {
        int x = 0;
        double s = 0;
        while (true) {
            s += -std::log(1.0 - U(gen)) / (nac[x] + mue[x]);
            if (s > t) break;
            x = salto(x);
        }
        frec[x] += 1.0 / M;
    }
    for (int j = 0; j < N; ++j) assert(std::abs(frec[j] - acum[j]) < 0.005);

    // Fracción de tiempo a largo plazo en cada estado.
    std::vector<double> tiempo(N, 0.0);
    int x = 0;
    double total = 0;
    for (int k = 0; k < 2000000; ++k) {
        const double w = -std::log(1.0 - U(gen)) / (nac[x] + mue[x]);
        tiempo[x] += w; total += w;
        x = salto(x);
    }
    for (int j = 0; j < N; ++j) assert(std::abs(tiempo[j] / total - pi[j]) < 0.005);
    std::printf("P(1.2)(0,0)=%.4f simulada %.4f; pi_0=%.4f\n", acum[0], frec[0], pi[0]);
    return 0;
}
