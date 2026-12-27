// Capítulo 4: teoría del paralelismo.
// - Leyes de Amdahl (con y sin comunicación), Gustafson y Amdahl híbrida.
// - Planificación de un grafo de tareas: camino crítico y cota de Brent.
// - Suma prefija paralela (escaneo) y reducción con std::execution / hilos.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <functional>
#include <iostream>
#include <numeric>
#include <queue>
#include <thread>
#include <vector>

double amdahl(double fs, double p) { return 1.0 / (fs + (1.0 - fs) / p); }
double amdahl_com(double fs, double p, double tc_sobre_t1) {   // Tp = T1(Fs + Fp/p) + Tc
    return 1.0 / (fs + (1.0 - fs) / p + tc_sobre_t1);
}
double gustafson(double fs, double p) { return p - fs * (p - 1); }
double amdahl_hibrida(double fs, double P, double c) {           // P nodos de c núcleos
    return P / (fs + (1.0 - fs) / c);                             // T1/T_{P,c} <= P/Fs
}

// Grafo de tareas de coste unitario: duración con p procesadores (lista voraz).
struct Grafo {
    int n;
    std::vector<std::vector<int>> succ;
    std::vector<int> pred_count;
    explicit Grafo(int n) : n{n}, succ(n), pred_count(n) {}
    void arista(int a, int b) { succ[a].push_back(b); ++pred_count[b]; }
    int camino_critico() const {
        std::vector<int> nivel(n, 1), pc = pred_count;
        std::queue<int> q;
        for (int i = 0; i < n; ++i) if (pc[i] == 0) q.push(i);
        int t = 0;
        while (!q.empty()) {
            int v = q.front(); q.pop();
            t = std::max(t, nivel[v]);
            for (int w : succ[v]) { nivel[w] = std::max(nivel[w], nivel[v] + 1); if (--pc[w] == 0) q.push(w); }
        }
        return t;
    }
    int planifica(int p) const {        // en cada paso ejecuta hasta p tareas listas
        std::vector<int> pc = pred_count, listas;
        for (int i = 0; i < n; ++i) if (pc[i] == 0) listas.push_back(i);
        int pasos = 0, hechas = 0;
        while (hechas < n) {
            ++pasos;
            int k = std::min<int>(p, static_cast<int>(listas.size()));
            std::vector<int> ahora(listas.begin(), listas.begin() + k);
            listas.erase(listas.begin(), listas.begin() + k);
            for (int v : ahora) { ++hechas; for (int w : succ[v]) if (--pc[w] == 0) listas.push_back(w); }
        }
        return pasos;
    }
};

// Escaneo inclusivo paralelo en tres fases (bloques por hilo).
std::vector<long long> escaneo_paralelo(const std::vector<long long>& x, unsigned h) {
    std::vector<long long> y(x.size());
    std::vector<long long> totales(h, 0);
    std::size_t b = (x.size() + h - 1) / h;
    auto fase = [&](auto cuerpo) {
        std::vector<std::jthread> hilos;
        for (unsigned t = 0; t < h; ++t) hilos.emplace_back(cuerpo, t);
    };
    fase([&](unsigned t) {                                  // 1. escaneo local
        std::size_t i0 = t * b, i1 = std::min(x.size(), i0 + b);
        if (i0 >= i1) return;
        std::inclusive_scan(x.begin() + i0, x.begin() + i1, y.begin() + i0);
        totales[t] = y[i1 - 1];
    });
    std::exclusive_scan(totales.begin(), totales.end(), totales.begin(), 0LL);   // 2. secuencial, h elementos
    fase([&](unsigned t) {                                  // 3. desplazamiento
        std::size_t i0 = t * b, i1 = std::min(x.size(), i0 + b);
        for (std::size_t i = i0; i < i1; ++i) y[i] += totales[t];
    });
    return y;
}

int main() {
    // Amdahl: S_p <= 1/Fs.
    assert(std::abs(amdahl(0.1, 1e9) - 10.0) < 1e-6);
    assert(amdahl(0.05, 16) < 16 && amdahl(0.05, 16) > 9);
    // Con comunicación, el speedup es aún menor.
    assert(amdahl_com(0.05, 16, 0.01) < amdahl(0.05, 16));
    // Gustafson: escalado débil, crece linealmente.
    assert(gustafson(0.1, 100) == 100 - 0.1 * 99);
    std::cout << "p=64, Fs=0.05: Amdahl " << amdahl(0.05, 64) << ", Gustafson " << gustafson(0.05, 64) << "\n";
    // Híbrido: limitado por P/Fs, no por P*c.
    assert(amdahl_hibrida(0.1, 8, 1e9) < 80.0 + 1e-6 && amdahl_hibrida(0.1, 8, 16) < 8 * 16);

    // Brent: Tp <= t + (m - t)/p con t = camino crítico y m = número de tareas.
    // Grafo: árbol de reducción de 16 hojas (15 nodos internos), más 8 tareas independientes.
    Grafo g(16 + 15 + 8);
    int siguiente = 16;
    std::vector<int> nivel(16);
    std::iota(nivel.begin(), nivel.end(), 0);
    while (nivel.size() > 1) {
        std::vector<int> nuevo;
        for (std::size_t i = 0; i < nivel.size(); i += 2) {
            g.arista(nivel[i], siguiente); g.arista(nivel[i + 1], siguiente);
            nuevo.push_back(siguiente++);
        }
        nivel = nuevo;
    }
    int t = g.camino_critico(), m = g.n;
    assert(t == 5);
    for (int p : {1, 2, 4, 8, 64}) {
        int tp = g.planifica(p);
        double cota = t + static_cast<double>(m - t) / p;
        assert(tp >= t && tp >= (m + p - 1) / p && tp <= cota);
        std::cout << "p=" << p << ": T_p=" << tp << " <= cota de Brent " << cota << "\n";
    }

    // Escaneo paralelo frente a secuencial.
    std::vector<long long> x(1'000'003);
    std::iota(x.begin(), x.end(), 1LL);
    std::vector<long long> ref(x.size());
    std::inclusive_scan(x.begin(), x.end(), ref.begin());
    assert(escaneo_paralelo(x, 4) == ref);
    assert(ref.back() == static_cast<long long>(x.size()) * (static_cast<long long>(x.size()) + 1) / 2);
    // Reducción: reduce permite reordenar (operación asociativa y conmutativa).
    assert(std::reduce(x.begin(), x.end(), 0LL) == ref.back());
    std::cout << "escaneo paralelo correcto\n";
}
