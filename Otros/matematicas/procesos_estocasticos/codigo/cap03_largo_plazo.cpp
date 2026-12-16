// Capítulo 3: comportamiento a largo plazo.
// Distribución estacionaria de una cadena de nacimiento y muerte (que es reversible),
// convergencia de P^n hacia ella con distancia en variación total decreciente,
// teorema ergódico (frecuencias de visita) y fórmula de Kac E_i[T_i] = 1 / pi_i.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    const int N = 6;  // estados 0..5
    std::vector<std::vector<double>> P(N, std::vector<double>(N, 0.0));
    for (int i = 0; i < N; ++i) {
        const double sube = (i < N - 1) ? 0.3 : 0.0, baja = (i > 0) ? 0.5 : 0.0;
        if (i < N - 1) P[i][i + 1] = sube;
        if (i > 0) P[i][i - 1] = baja;
        P[i][i] = 1 - sube - baja;
    }
    // Equilibrio detallado: pi_{i+1} = pi_i * p_i / q_{i+1}.
    std::vector<double> pi(N, 1.0);
    for (int i = 0; i + 1 < N; ++i) pi[i + 1] = pi[i] * P[i][i + 1] / P[i + 1][i];
    double z = 0;
    for (double v : pi) z += v;
    for (double& v : pi) v /= z;
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) assert(std::abs(pi[i] * P[i][j] - pi[j] * P[j][i]) < 1e-15);

    // Distancia en variación total d(n) = max_i ||P^n(i,.) - pi||_TV, no creciente.
    std::vector<std::vector<double>> Pn(N, std::vector<double>(N, 0.0));
    for (int i = 0; i < N; ++i) Pn[i][i] = 1;
    double anterior = 1e9;
    for (int n = 1; n <= 200; ++n) {
        std::vector<std::vector<double>> Q(N, std::vector<double>(N, 0.0));
        for (int i = 0; i < N; ++i)
            for (int k = 0; k < N; ++k)
                for (int j = 0; j < N; ++j) Q[i][j] += Pn[i][k] * P[k][j];
        Pn = Q;
        double d = 0;
        for (int i = 0; i < N; ++i) {
            double tv = 0;
            for (int j = 0; j < N; ++j) tv += std::abs(Pn[i][j] - pi[j]);
            d = std::max(d, tv / 2);
        }
        assert(d <= anterior + 1e-15);
        anterior = d;
    }
    assert(anterior < 1e-10);

    // Teorema ergódico y fórmula de Kac.
    std::mt19937_64 gen(3);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    const long long pasos = 4000000;
    std::vector<double> visitas(N, 0.0);
    int x = 0;
    long long ultimo = 0, retornos = 0;
    double sumaRet = 0;
    for (long long t = 1; t <= pasos; ++t) {
        double u = U(gen), s = 0;
        for (int j = 0; j < N; ++j) { s += P[x][j]; if (u < s) { x = j; break; } }
        visitas[x] += 1;
        if (x == 0) { sumaRet += double(t - ultimo); ultimo = t; ++retornos; }
    }
    for (int j = 0; j < N; ++j) assert(std::abs(visitas[j] / pasos - pi[j]) < 0.005);
    assert(std::abs(sumaRet / retornos - 1 / pi[0]) < 0.02 / pi[0]);
    std::printf("pi_0=%.4f  E_0[T_0]=%.4f  1/pi_0=%.4f\n", pi[0], sumaRet / retornos, 1 / pi[0]);
    return 0;
}
