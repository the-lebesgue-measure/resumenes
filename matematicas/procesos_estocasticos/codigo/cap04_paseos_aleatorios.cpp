// Capítulo 4: paseos aleatorios y redes eléctricas.
// Probabilidad de retorno P(S_2n = 0) = C(2n, n) / 4^n del paseo simple en Z,
// y probabilidad de llegar a b antes que a a en un grafo con conductancias como
// voltaje (función armónica) resuelto por Gauss-Seidel contra la simulación.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    std::mt19937_64 gen(11);
    std::bernoulli_distribution moneda(0.5);

    // P(S_2n = 0) con n = 5: C(10,5)/4^5 = 252/1024.
    const int M = 400000;
    int ceros = 0;
    for (int r = 0; r < M; ++r) {
        int s = 0;
        for (int k = 0; k < 10; ++k) s += moneda(gen) ? 1 : -1;
        ceros += (s == 0);
    }
    assert(std::abs(double(ceros) / M - 252.0 / 1024.0) < 0.004);

    // Red: vértices 0..4 con conductancias simétricas; a = 0 a voltaje 0, b = 4 a voltaje 1.
    const int V = 5;
    double c[V][V] = {};
    auto arista = [&](int i, int j, double w) { c[i][j] = c[j][i] = w; };
    arista(0, 1, 1); arista(1, 2, 2); arista(1, 3, 1); arista(2, 3, 3); arista(2, 4, 1); arista(3, 4, 2); arista(0, 3, 0.5);
    std::vector<double> v(V, 0.0);
    v[4] = 1;
    for (int it = 0; it < 2000; ++it)
        for (int x = 1; x <= 3; ++x) {  // v(x) = sum_y c(x,y) v(y) / c(x)
            double num = 0, den = 0;
            for (int y = 0; y < V; ++y) { num += c[x][y] * v[y]; den += c[x][y]; }
            v[x] = num / den;
        }
    // Paseo con P(x, y) = c(x, y) / c(x) desde 1: frecuencia de llegar a 4 antes que a 0.
    std::uniform_real_distribution<double> U(0.0, 1.0);
    int exitos = 0;
    for (int r = 0; r < M; ++r) {
        int x = 1;
        while (x != 0 && x != 4) {
            double tot = 0;
            for (int y = 0; y < V; ++y) tot += c[x][y];
            double u = U(gen) * tot, s = 0;
            for (int y = 0; y < V; ++y) { s += c[x][y]; if (u < s) { x = y; break; } }
        }
        exitos += (x == 4);
    }
    assert(std::abs(double(exitos) / M - v[1]) < 0.004);

    // Corriente total y resistencia efectiva: i = sum_y c(0,y)(v(y) - v(0)), R_ef = 1 / i,
    // y P_a(llegar a b antes de volver a a) = 1 / (c(a) R_ef).
    double i0 = 0, ca = 0;
    for (int y = 0; y < V; ++y) { i0 += c[0][y] * v[y]; ca += c[0][y]; }
    const double Ref = 1 / i0;
    int escapes = 0;
    for (int r = 0; r < M; ++r) {
        int x = 0;
        do {
            double tot = 0;
            for (int y = 0; y < V; ++y) tot += c[x][y];
            double u = U(gen) * tot, s = 0;
            for (int y = 0; y < V; ++y) { s += c[x][y]; if (u < s) { x = y; break; } }
        } while (x != 0 && x != 4);
        escapes += (x == 4);
    }
    assert(std::abs(double(escapes) / M - 1 / (ca * Ref)) < 0.004);
    std::printf("v(1)=%.4f  R_ef=%.4f  P_escape=%.4f\n", v[1], Ref, 1 / (ca * Ref));
    return 0;
}
