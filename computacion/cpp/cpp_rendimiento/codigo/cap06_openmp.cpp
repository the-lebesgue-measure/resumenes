// Capítulo 6: OpenMP. Compilar con -fopenmp.
// - Región paralela, datos compartidos y privados.
// - Bucle paralelo con reducción; planificaciones static/dynamic sobre carga desequilibrada.
// - critical, atomic, single, barrier.
// - Tareas: Fibonacci recursivo y dependencias.
// - simd.
#include <omp.h>

#include <cassert>
#include <cmath>
#include <iostream>
#include <numbers>
#include <numeric>
#include <vector>

long long fib(int n) {
    if (n < 2) return n;
    if (n < 20) return fib(n - 1) + fib(n - 2);       // umbral: evita tareas demasiado pequeñas
    long long a = 0, b = 0;
#pragma omp task shared(a)
    a = fib(n - 1);
#pragma omp task shared(b)
    b = fib(n - 2);
#pragma omp taskwait
    return a + b;
}

double trabajo(int i) {          // carga creciente con i: desequilibrada
    double s = 0;
    for (int k = 0; k < i; ++k) s += std::sin(k * 1e-3);
    return s;
}

int main() {
    omp_set_num_threads(4);

    // 1. Región paralela: cada hilo tiene su propio id (privado); 'cuenta' es compartida.
    int cuenta = 0;
#pragma omp parallel
    {
        int id = omp_get_thread_num();          // privada: declarada dentro de la región
        (void)id;
#pragma omp atomic
        ++cuenta;
    }
    std::cout << "hilos en la región: " << cuenta << "\n";
    assert(cuenta >= 1);

    // 2. Bucle paralelo con reducción.
    const int n = 10'000'000;
    double s = 0;
#pragma omp parallel for reduction(+ : s)
    for (int i = 1; i <= n; ++i) s += 1.0 / (static_cast<double>(i) * i);
    assert(std::abs(s - std::numbers::pi * std::numbers::pi / 6) < 1e-6);

    // 3. Planificación: static frente a dynamic con carga desequilibrada.
    const int m = 20'000;
    double rs = 0, rd = 0;
    double t0 = omp_get_wtime();
#pragma omp parallel for schedule(static) reduction(+ : rs)
    for (int i = 0; i < m; ++i) rs += trabajo(i);
    double t1 = omp_get_wtime();
#pragma omp parallel for schedule(dynamic, 64) reduction(+ : rd)
    for (int i = 0; i < m; ++i) rd += trabajo(i);
    double t2 = omp_get_wtime();
    assert(std::abs(rs - rd) < 1e-6 * std::abs(rs));
    std::cout << "static: " << (t1 - t0) * 1e3 << " ms; dynamic: " << (t2 - t1) * 1e3 << " ms\n";

    // 4. collapse: dos bucles anidados repartidos como uno.
    std::vector<int> mat(1000 * 1000);
#pragma omp parallel for collapse(2)
    for (int i = 0; i < 1000; ++i)
        for (int j = 0; j < 1000; ++j) mat[i * 1000 + j] = i + j;
    assert(mat[999 * 1000 + 999] == 1998);

    // 5. critical, single y barrier.
    std::vector<int> visitados;
    int inicializado = 0;
#pragma omp parallel
    {
#pragma omp single
        inicializado = 1;                       // un solo hilo; barrera implícita al final
        assert(inicializado == 1);
#pragma omp critical
        visitados.push_back(omp_get_thread_num());
#pragma omp barrier
#pragma omp single
        assert(static_cast<int>(visitados.size()) == omp_get_num_threads());
    }

    // 6. Tareas.
    long long f = 0;
#pragma omp parallel
#pragma omp single
    f = fib(30);
    assert(f == 832040);

    // Dependencias: a -> b -> c se ejecutan en orden aunque sean tareas.
    int x = 0;
#pragma omp parallel
#pragma omp single
    {
#pragma omp task depend(out : x)
        x = 1;
#pragma omp task depend(inout : x)
        x *= 10;
#pragma omp task depend(inout : x)
        x += 2;
#pragma omp taskwait
    }
    assert(x == 12);

    // 7. simd con reducción.
    std::vector<float> a(1 << 20, 1.5f), b(1 << 20, 2.0f);
    float dot = 0;
#pragma omp simd reduction(+ : dot)
    for (std::size_t i = 0; i < a.size(); ++i) dot += a[i] * b[i];
    assert(dot == 3.0f * (1 << 20));
    std::cout << "OpenMP: todas las comprobaciones superadas\n";
}
