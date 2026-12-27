// Capítulo 6: procesos de renovación.
// Con tiempos entre renovaciones uniformes en (0, 1), la ecuación de renovación da
// m(t) = e^t - 1 para t <= 1. Se comprueban además el teorema elemental N(t)/t -> 1/mu,
// la paradoja de la inspección (el intervalo que contiene a t mide en media E X^2 / E X)
// y la disponibilidad de un proceso alterno E(encendido) / (E(encendido) + E(apagado)).
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

int main() {
    std::mt19937_64 gen(17);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    const int M = 400000;

    // m(t) = E N(t) para t = 0,7 (función de renovación de la uniforme).
    const double t = 0.7;
    double sN = 0;
    for (int r = 0; r < M; ++r) {
        double s = 0;
        int n = 0;
        while ((s += U(gen)) <= t) ++n;
        sN += n;
    }
    assert(std::abs(sN / M - (std::exp(t) - 1)) < 0.005);

    // Teorema elemental y paradoja de la inspección con T grande.
    const double T = 50.0;
    double sNT = 0, sLong = 0;
    for (int r = 0; r < 50000; ++r) {
        double s = 0, x = 0;
        int n = 0;
        while (true) {
            x = U(gen);
            if (s + x > T) break;
            s += x;
            ++n;
        }
        sNT += n; sLong += x;  // x es el intervalo que contiene a T
    }
    assert(std::abs(sNT / 50000 / T - 2.0) < 0.01);         // 1/mu = 2
    assert(std::abs(sLong / 50000 - (1.0 / 3) / 0.5) < 0.01); // E X^2 / E X = 2/3 > 1/2

    // Proceso alterno: encendido Exp(media 3), apagado uniforme (0, 2) (media 1).
    double encendido = 0, total = 0;
    for (int r = 0; r < M; ++r) {
        const double on = -3.0 * std::log(1.0 - U(gen)), off = 2.0 * U(gen);
        encendido += on; total += on + off;
    }
    assert(std::abs(encendido / total - 0.75) < 0.003);
    std::printf("m(0.7)=%.4f (e^0.7-1=%.4f)  N(T)/T=%.4f  longitud=%.4f\n", sN / M, std::exp(t) - 1, sNT / 50000 / T,
                sLong / 50000);
    return 0;
}
