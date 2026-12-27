// Capítulo 6: concurrencia en la biblioteca estándar.
// jthread con stop_token, scoped_lock sin interbloqueo, shared_mutex para lectores/escritores,
// call_once, latch y barrier, semáforos, async y paralelismo de datos con hilos.
#include <atomic>
#include <barrier>
#include <cassert>
#include <chrono>
#include <future>
#include <iostream>
#include <latch>
#include <mutex>
#include <numeric>
#include <semaphore>
#include <shared_mutex>
#include <thread>
#include <vector>

struct Cuenta {
    std::mutex m;
    long long saldo;
    explicit Cuenta(long long s) : saldo{s} {}
};

// Transferencia: scoped_lock adquiere ambos mutex sin interbloqueo, en cualquier orden.
void transfiere(Cuenta& de, Cuenta& a, long long x) {
    std::scoped_lock lk{de.m, a.m};
    de.saldo -= x;
    a.saldo += x;
}

class Configuracion {                           // muchos lectores, pocos escritores
    mutable std::shared_mutex m;
    int valor = 0;
public:
    int lee() const { std::shared_lock lk{m}; return valor; }
    void escribe(int v) { std::unique_lock lk{m}; valor = v; }
};

int main() {
    // 1. jthread: se une solo al destruirse y admite cancelación cooperativa.
    std::atomic<long long> vueltas{0};
    {
        std::jthread trabajador([&](std::stop_token st) {
            while (!st.stop_requested()) ++vueltas;
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        trabajador.request_stop();
    }
    assert(vueltas > 0);

    // 2. Transferencias cruzadas concurrentes: el total se conserva y no hay interbloqueo.
    Cuenta A(1000), B(1000);
    {
        std::jthread t1([&] { for (int i = 0; i < 10'000; ++i) transfiere(A, B, 1); });
        std::jthread t2([&] { for (int i = 0; i < 10'000; ++i) transfiere(B, A, 1); });
    }
    assert(A.saldo + B.saldo == 2000 && A.saldo == 1000);

    // 3. Lectores y escritores.
    Configuracion cfg;
    {
        std::vector<std::jthread> hs;
        hs.emplace_back([&] { for (int i = 1; i <= 100; ++i) cfg.escribe(i); });
        for (int r = 0; r < 3; ++r) hs.emplace_back([&] { for (int i = 0; i < 1000; ++i) assert(cfg.lee() >= 0); });
    }
    assert(cfg.lee() == 100);

    // 4. call_once: inicialización única con varios hilos.
    std::once_flag bandera;
    std::atomic<int> inits{0};
    {
        std::vector<std::jthread> hs;
        for (int i = 0; i < 8; ++i) hs.emplace_back([&] { std::call_once(bandera, [&] { ++inits; }); });
    }
    assert(inits == 1);

    // 5. latch (un solo uso) y barrier (fases repetidas).
    const int H = 4;
    std::latch listos(H);
    std::vector<int> fase_vista(H, 0);
    int fase = 0;
    std::barrier sincro(H, [&]() noexcept { ++fase; });   // la función de compleción corre una vez por fase
    {
        std::vector<std::jthread> hs;
        for (int t = 0; t < H; ++t)
            hs.emplace_back([&, t] {
                listos.count_down();
                listos.wait();
                for (int k = 0; k < 3; ++k) sincro.arrive_and_wait();
                fase_vista[t] = fase;
            });
    }
    for (int f : fase_vista) assert(f == 3);

    // 6. Semáforo contador: como mucho 2 hilos en la sección a la vez.
    std::counting_semaphore<2> sem(2);
    std::atomic<int> dentro{0}, maximo{0};
    {
        std::vector<std::jthread> hs;
        for (int t = 0; t < 6; ++t)
            hs.emplace_back([&] {
                sem.acquire();
                int d = ++dentro;
                int m = maximo.load();
                while (d > m && !maximo.compare_exchange_weak(m, d)) {}
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                --dentro;
                sem.release();
            });
    }
    assert(maximo <= 2);

    // 7. Paralelismo de datos con async: suma por bloques.
    std::vector<double> x(1'000'000, 0.5);
    std::vector<std::future<double>> partes;
    const std::size_t b = x.size() / H;
    for (int t = 0; t < H; ++t)
        partes.push_back(std::async(std::launch::async, [&, t] {
            return std::accumulate(x.begin() + t * b, x.begin() + (t + 1) * b, 0.0);
        }));
    double total = 0;
    for (auto& f : partes) total += f.get();
    assert(total == 500'000.0);
    std::cout << "concurrencia: todas las comprobaciones superadas\n";
}
