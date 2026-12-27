// Capítulo 2: la jerarquía de memoria.
// - Simulador de caché asociativa por conjuntos con LRU: fallos de conflicto.
// - Recorrido por filas frente a por columnas; acceso con paso.
// - Trasposición ingenua frente a trasposición por bloques.
// - Modelo del techo (roofline).
// - Compartición falsa: acumuladores contiguos frente a separados por líneas de caché.
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <list>
#include <thread>
#include <vector>

template <typename F>
double milisegundos(F&& f) {
    auto t0 = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

// Caché de `conjuntos` x `vias` líneas de `linea` bytes, reemplazo LRU.
class Cache {
    std::size_t conjuntos, vias, linea;
    std::vector<std::list<std::uint64_t>> sets;   // etiquetas, la más reciente delante
public:
    std::size_t aciertos = 0, fallos = 0;
    Cache(std::size_t c, std::size_t v, std::size_t l) : conjuntos{c}, vias{v}, linea{l}, sets(c) {}
    void accede(std::uint64_t direccion) {
        std::uint64_t bloque = direccion / linea;
        auto& s = sets[bloque % conjuntos];
        std::uint64_t etiqueta = bloque / conjuntos;
        auto it = std::find(s.begin(), s.end(), etiqueta);
        if (it != s.end()) { ++aciertos; s.splice(s.begin(), s, it); return; }
        ++fallos;
        s.push_front(etiqueta);
        if (s.size() > vias) s.pop_back();
    }
};

double roofline(double pico, double ancho_banda, double intensidad) {
    return std::min(pico, ancho_banda * intensidad);
}

struct alignas(64) Separado { long long valor = 0; };

int main() {
    // 1. Fallos de conflicto (Eijkhout HPC, §1.3.5): tres vectores separados por el tamaño
    //    de la caché chocan en una caché de correspondencia directa, no en una de 4 vías.
    const std::size_t L = 64, tam = 64 * 1024;
    for (std::size_t vias : {1u, 4u}) {
        Cache c(tam / L / vias, vias, L);
        for (std::uint64_t i = 0; i < 4096; ++i)
            for (std::uint64_t k = 0; k < 3; ++k) c.accede(k * tam + i * 8);
        std::cout << vias << " vía(s): " << c.fallos << " fallos de " << c.fallos + c.aciertos << "\n";
        if (vias == 1) assert(c.fallos == 3 * 4096);      // todo falla
        else assert(c.fallos == 3 * 4096 / 8);             // un fallo por línea
    }

    // 2. Paso: con paso k se usa 1 de cada k elementos de cada línea.
    {
        Cache c1(512, 8, 64), c8(512, 8, 64);
        for (std::uint64_t i = 0; i < 1 << 16; ++i) c1.accede(8 * i);            // paso 1
        for (std::uint64_t i = 0; i < 1 << 16; ++i) c8.accede(8 * 8 * i);        // paso 8
        assert(c8.fallos == 8 * c1.fallos);
    }

    // 3. Filas frente a columnas y trasposición por bloques.
    const int n = 2048;
    std::vector<double> a(static_cast<std::size_t>(n) * n), b(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = static_cast<double>(i);
    double sf = 0, sc = 0;
    double tf = milisegundos([&] { for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) sf += a[i * n + j]; });
    double tc = milisegundos([&] { for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) sc += a[i * n + j]; });
    std::cout << "por filas: " << tf << " ms; por columnas: " << tc << " ms (sumas " << (sf == sc) << ")\n";

    double tn = milisegundos([&] {
        for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) b[j * n + i] = a[i * n + j];
    });
    std::vector<double> b2(a.size());
    const int bs = 32;
    double tb = milisegundos([&] {
        for (int ii = 0; ii < n; ii += bs)
            for (int jj = 0; jj < n; jj += bs)
                for (int i = ii; i < std::min(n, ii + bs); ++i)
                    for (int j = jj; j < std::min(n, jj + bs); ++j) b2[j * n + i] = a[i * n + j];
    });
    assert(b == b2);
    std::cout << "trasposición ingenua: " << tn << " ms; por bloques: " << tb << " ms\n";

    // 4. Roofline: pico 100 Gflop/s, 20 GB/s. AXPY (2/3 flop por dato de 8 bytes) frente a GEMM.
    double axpy = roofline(100, 20, (2.0 / 3.0) / 8.0);
    double gemm = roofline(100, 20, (2.0 * 1000 / 3.0) / 8.0);
    assert(axpy < 100 && gemm == 100);
    std::cout << "roofline: axpy " << axpy << " Gflop/s (limitado por memoria); gemm " << gemm << "\n";

    // 5. Compartición falsa (Eijkhout HPC, §1.4.2).
    const unsigned h = std::max(2u, std::min(4u, std::thread::hardware_concurrency()));
    const long long iter = 20'000'000;
    std::vector<long long> juntos(h);
    std::vector<Separado> separados(h);
    auto lanza = [&](auto&& cuerpo) {
        std::vector<std::thread> hilos;
        for (unsigned t = 0; t < h; ++t) hilos.emplace_back(cuerpo, t);
        for (auto& th : hilos) th.join();
    };
    double tj = milisegundos([&] { lanza([&](unsigned t) {
        for (long long i = 0; i < iter; ++i) { juntos[t] += i & 1; std::atomic_signal_fence(std::memory_order_seq_cst); } }); });
    double ts = milisegundos([&] { lanza([&](unsigned t) {
        for (long long i = 0; i < iter; ++i) { separados[t].valor += i & 1; std::atomic_signal_fence(std::memory_order_seq_cst); } }); });
    for (unsigned t = 0; t < h; ++t) assert(juntos[t] == iter / 2 && separados[t].valor == iter / 2);
    std::cout << "compartición falsa: contiguos " << tj << " ms; separados " << ts << " ms\n";
}
