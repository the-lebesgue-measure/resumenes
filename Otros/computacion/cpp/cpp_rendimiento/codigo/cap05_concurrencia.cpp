// Capítulo 5: concurrencia en C++.
// - Contador con carrera evitada por std::atomic; publicación release/acquire.
// - Cerrojo de giro con std::atomic_flag.
// - Cola concurrente productor--consumidor con mutex y variable de condición.
// - Futuros, promesas, packaged_task; división y conquista con std::async.
// - Algoritmos paralelos: reduce, transform_reduce, inclusive_scan.
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <functional>
#include <future>
#include <iostream>
#include <mutex>
#include <numeric>
#include <optional>
#include <queue>
#include <thread>
#include <vector>

class CerrojoGiro {
    std::atomic_flag f = ATOMIC_FLAG_INIT;
public:
    void lock() { while (f.test_and_set(std::memory_order_acquire)) f.wait(true, std::memory_order_relaxed); }
    void unlock() { f.clear(std::memory_order_release); f.notify_one(); }
};

template <typename T>
class ColaConcurrente {
    std::queue<T> q;
    mutable std::mutex m;
    std::condition_variable cv;
    bool cerrada = false;
public:
    void push(T x) {
        { std::lock_guard lk{m}; q.push(std::move(x)); }
        cv.notify_one();
    }
    void cierra() {
        { std::lock_guard lk{m}; cerrada = true; }
        cv.notify_all();
    }
    std::optional<T> pop() {                 // bloquea hasta que hay dato o la cola se cierra
        std::unique_lock lk{m};
        cv.wait(lk, [&] { return !q.empty() || cerrada; });
        if (q.empty()) return std::nullopt;
        T x = std::move(q.front());
        q.pop();
        return x;
    }
};

long long suma_dyv(const long long* b, const long long* e) {   // división y conquista con tareas
    if (e - b < 100'000) return std::accumulate(b, e, 0LL);
    const long long* m = b + (e - b) / 2;
    auto izq = std::async(std::launch::async, suma_dyv, b, m);
    long long der = suma_dyv(m, e);
    return izq.get() + der;
}

int main() {
    const int H = 4, N = 100'000;

    // 1. Contador atómico: sin carrera de datos.
    std::atomic<int> contador{0};
    {
        std::vector<std::jthread> hs;
        for (int t = 0; t < H; ++t) hs.emplace_back([&] { for (int i = 0; i < N; ++i) contador.fetch_add(1, std::memory_order_relaxed); });
    }
    assert(contador.load() == H * N);

    // 2. Publicación release/acquire: el dato escrito antes del release es visible tras el acquire.
    for (int rep = 0; rep < 100; ++rep) {
        int dato = 0;
        std::atomic<bool> listo{false};
        std::jthread productor([&] { dato = 42; listo.store(true, std::memory_order_release); });
        std::jthread consumidor([&] {
            while (!listo.load(std::memory_order_acquire)) {}
            assert(dato == 42);
        });
    }

    // 3. Cerrojo de giro protegiendo una variable no atómica.
    CerrojoGiro cg;
    long long total = 0;
    {
        std::vector<std::jthread> hs;
        for (int t = 0; t < H; ++t) hs.emplace_back([&] { for (int i = 0; i < N; ++i) { std::lock_guard lk{cg}; ++total; } });
    }
    assert(total == static_cast<long long>(H) * N);

    // 4. Productor--consumidor.
    ColaConcurrente<int> cola;
    std::atomic<long long> recibido{0};
    {
        std::vector<std::jthread> consumidores;
        for (int t = 0; t < H; ++t)
            consumidores.emplace_back([&] { while (auto x = cola.pop()) recibido += *x; });
        for (int i = 1; i <= N; ++i) cola.push(i);
        cola.cierra();
    }
    assert(recibido == static_cast<long long>(N) * (N + 1) / 2);

    // 5. Promesa/futuro, excepciones a través del futuro y packaged_task.
    std::promise<int> pr;
    std::future<int> fu = pr.get_future();
    std::jthread([p = std::move(pr)]() mutable { p.set_value(7); });
    assert(fu.get() == 7);

    auto fallo = std::async(std::launch::async, []() -> int { throw std::runtime_error("error en la tarea"); });
    bool capturada = false;
    try { fallo.get(); } catch (const std::runtime_error&) { capturada = true; }
    assert(capturada);

    std::packaged_task<int(int, int)> tarea([](int a, int b) { return a * b; });
    auto ft = tarea.get_future();
    std::jthread th(std::move(tarea), 6, 7);
    assert(ft.get() == 42);

    std::promise<void> salida;
    std::shared_future<void> senal = salida.get_future().share();   // varios esperan la misma señal
    std::atomic<int> despiertos{0};
    {
        std::vector<std::jthread> hs;
        for (int t = 0; t < H; ++t) hs.emplace_back([senal, &despiertos] { senal.wait(); ++despiertos; });
        salida.set_value();
    }
    assert(despiertos == H);

    // 6. División y conquista con tareas.
    std::vector<long long> v(2'000'000);
    std::iota(v.begin(), v.end(), 1LL);
    long long esperado = static_cast<long long>(v.size()) * (static_cast<long long>(v.size()) + 1) / 2;
    assert(suma_dyv(v.data(), v.data() + v.size()) == esperado);

    // 7. Algoritmos de reducción y escaneo.
    assert(std::reduce(v.begin(), v.end(), 0LL) == esperado);
    long long cuadrados = std::transform_reduce(v.begin(), v.begin() + 1000, 0LL, std::plus<>{},
                                                [](long long x) { return x * x; });
    assert(cuadrados == 1000LL * 1001 * 2001 / 6);
    std::vector<long long> pref(v.size());
    std::inclusive_scan(v.begin(), v.end(), pref.begin());
    assert(pref.back() == esperado);
    std::cout << "concurrencia: todas las comprobaciones superadas\n";
}
