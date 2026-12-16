// Capítulo 5: el proceso de Poisson.
// Construcción con tiempos entre llegadas exponenciales (inversión), E N(t) = Var N(t) = lambda t,
// adelgazamiento (clasificación de sucesos), llegadas condicionadas uniformes
// (E[S_1 | N(t) = n] = t / (n + 1)) y media y varianza del Poisson compuesto.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

int main() {
    std::mt19937_64 gen(5);
    std::uniform_real_distribution<double> U(0.0, 1.0);
    const double lambda = 2.5, t = 4.0, p = 0.3;
    const int M = 200000;
    double sN = 0, sN2 = 0, sA = 0, sB = 0, sAB = 0, sCond = 0, cCond = 0, sC = 0, sC2 = 0;
    for (int r = 0; r < M; ++r) {
        double s = 0, primero = -1, comp = 0;
        int n = 0, a = 0, b = 0;
        while (true) {
            s += -std::log(1.0 - U(gen)) / lambda;   // Exp(lambda) por inversión
            if (s > t) break;
            ++n;
            if (primero < 0) primero = s;
            if (U(gen) < p) ++a; else ++b;           // adelgazamiento
            comp += -std::log(1.0 - U(gen));         // saltos Exp(1) del Poisson compuesto
        }
        sN += n; sN2 += double(n) * n;
        sA += a; sB += b; sAB += double(a) * b;
        if (n == 10) { sCond += primero; cCond += 1; }
        sC += comp; sC2 += comp * comp;
    }
    const double mN = sN / M, vN = sN2 / M - mN * mN;
    assert(std::abs(mN - lambda * t) < 0.03);
    assert(std::abs(vN - lambda * t) < 0.15);
    // Los dos procesos adelgazados son Poisson independientes de medias p lambda t y (1-p) lambda t.
    const double mA = sA / M, mB = sB / M;
    assert(std::abs(mA - p * lambda * t) < 0.02);
    assert(std::abs(mB - (1 - p) * lambda * t) < 0.03);
    assert(std::abs(sAB / M - mA * mB) < 0.05);
    // Dado N(t) = n, los instantes son estadísticos de orden de n uniformes en [0, t].
    assert(cCond > 1000 && std::abs(sCond / cCond - t / 11) < 0.02);
    // Poisson compuesto con saltos Exp(1): media lambda t E Y = 10, varianza lambda t E Y^2 = 20.
    const double mC = sC / M, vC = sC2 / M - mC * mC;
    assert(std::abs(mC - 10.0) < 0.05);
    assert(std::abs(vC - 20.0) < 0.4);
    std::printf("E N=%.4f Var N=%.4f  E[S1|N=10]=%.4f (t/11=%.4f)\n", mN, vN, sCond / cCond, t / 11);
    return 0;
}
