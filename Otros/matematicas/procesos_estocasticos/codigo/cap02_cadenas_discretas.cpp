// Capítulo 2: cadenas de Markov en tiempo discreto.
// Ecuación de Chapman-Kolmogorov P^(m+n) = P^m P^n, simulación de una cadena por
// inversión de la fila de transición y ruina del jugador: probabilidad de ruina y
// duración media contra las fórmulas cerradas.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

using Matriz = std::vector<std::vector<double>>;

Matriz producto(const Matriz& A, const Matriz& B) {
    const std::size_t n = A.size();
    Matriz C(n, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t k = 0; k < n; ++k)
            for (std::size_t j = 0; j < n; ++j) C[i][j] += A[i][k] * B[k][j];
    return C;
}

Matriz potencia(Matriz A, int e) {
    Matriz R(A.size(), std::vector<double>(A.size(), 0.0));
    for (std::size_t i = 0; i < A.size(); ++i) R[i][i] = 1;
    while (e > 0) {
        if (e & 1) R = producto(R, A);
        A = producto(A, A);
        e >>= 1;
    }
    return R;
}

int paso(const std::vector<double>& fila, double u) {  // inversión de la ley discreta
    double s = 0;
    for (std::size_t j = 0; j < fila.size(); ++j) {
        s += fila[j];
        if (u < s) return int(j);
    }
    return int(fila.size()) - 1;
}

int main() {
    const Matriz P = {{0.5, 0.3, 0.2}, {0.1, 0.6, 0.3}, {0.4, 0.4, 0.2}};
    const Matriz P5 = potencia(P, 5), P2 = potencia(P, 2), P3 = potencia(P, 3);
    const Matriz P23 = producto(P2, P3);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) assert(std::abs(P5[i][j] - P23[i][j]) < 1e-12);

    // La frecuencia simulada de X_5 = j partiendo de 0 aproxima P^5(0, j).
    std::mt19937_64 gen(7);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    const int M = 200000;
    std::vector<double> frec(3, 0.0);
    for (int r = 0; r < M; ++r) {
        int x = 0;
        for (int k = 0; k < 5; ++k) x = paso(P[x], U(gen));
        frec[x] += 1.0 / M;
    }
    for (int j = 0; j < 3; ++j) assert(std::abs(frec[j] - P5[0][j]) < 0.005);

    // Ruina del jugador con p = 0,45, S = 10, capital inicial k = 4.
    const double p = 0.45, q = 0.55, r_ = q / p;
    const int S = 10, k0 = 4;
    const double ruina = (std::pow(r_, k0) - std::pow(r_, S)) / (1 - std::pow(r_, S));
    const double duracion = (k0 - S * (1 - std::pow(r_, k0)) / (1 - std::pow(r_, S))) / (q - p);
    std::bernoulli_distribution gana(p);
    double ruinas = 0, pasos = 0;
    for (int r = 0; r < M; ++r) {
        int x = k0, t = 0;
        while (x > 0 && x < S) { x += gana(gen) ? 1 : -1; ++t; }
        ruinas += (x == 0); pasos += t;
    }
    assert(std::abs(ruinas / M - ruina) < 0.005);
    assert(std::abs(pasos / M - duracion) < 0.15);
    std::printf("ruina: %.4f (exacta %.4f), duracion: %.3f (exacta %.3f)\n", ruinas / M, ruina, pasos / M, duracion);
    return 0;
}
