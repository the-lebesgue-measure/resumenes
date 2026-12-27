// Capítulo 2: funciones.
// Paso por valor y por referencia, argumentos por defecto, sobrecarga, recursión,
// constexpr, lambdas y capturas, lambdas genéricas, std::function, orden superior.
#include <cassert>
#include <cmath>
#include <functional>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

void incrementa_copia(int x) { ++x; }
void incrementa_ref(int& x) { ++x; }
double norma(const std::vector<double>& v) {        // referencia constante: sin copia
    double s = 0;
    for (double x : v) s += x * x;
    return std::sqrt(s);
}

double potencia(double x, int n = 2) { return std::pow(x, n); }   // argumento por defecto

int area(int lado) { return lado * lado; }               // sobrecarga por tipo de parámetro
double area(double radio) { return std::numbers::pi * radio * radio; }

constexpr long long factorial(int n) { return n <= 1 ? 1 : n * factorial(n - 1); }
static_assert(factorial(10) == 3'628'800);           // evaluada en compilación

auto tipo_final(int a, int b) -> long long { return static_cast<long long>(a) * b; }

// Función de orden superior: devuelve la derivada numérica de f.
std::function<double(double)> derivada(std::function<double(double)> f, double h = 1e-6) {
    return [f, h](double x) { return (f(x + h) - f(x - h)) / (2 * h); };
}

// Recursión con memoria: número de caminos en una rejilla.
long long caminos(int m, int n, std::vector<std::vector<long long>>& memo) {
    if (m == 0 || n == 0) return 1;
    auto& r = memo[m][n];
    if (r) return r;
    return r = caminos(m - 1, n, memo) + caminos(m, n - 1, memo);
}

int main() {
    int a = 1;
    incrementa_copia(a);
    assert(a == 1);
    incrementa_ref(a);
    assert(a == 2);
    assert(norma({3, 4}) == 5);
    assert(potencia(3) == 9 && potencia(2, 10) == 1024);
    assert(area(3) == 9 && std::abs(area(1.0) - std::numbers::pi) < 1e-15);
    assert(tipo_final(100000, 100000) == 10'000'000'000LL);

    // Capturas por valor y por referencia.
    int base = 10;
    auto por_valor = [base](int x) { return base + x; };
    auto por_ref = [&base](int x) { return base + x; };
    base = 20;
    assert(por_valor(1) == 11 && por_ref(1) == 21);
    // mutable: modifica su copia de la captura.
    auto contador = [n = 0]() mutable { return ++n; };
    contador();
    assert(contador() == 2);

    // Lambda genérica.
    auto suma = [](auto x, auto y) { return x + y; };
    assert(suma(1, 2) == 3 && suma(std::string("a"), "b") == "ab");

    // std::function y orden superior.
    auto dcos = derivada([](double x) { return std::sin(x); });
    assert(std::abs(dcos(0.0) - 1.0) < 1e-9);
    std::vector<std::function<int(int)>> tuberia = {[](int x) { return x + 1; }, [](int x) { return 2 * x; }};
    int v = 3;
    for (auto& f : tuberia) v = f(v);
    assert(v == 8);

    // Lambda recursiva (C++23: parámetro de objeto explícito).
    auto fib = [](this auto self, int n) -> long long { return n < 2 ? n : self(n - 1) + self(n - 2); };
    assert(fib(20) == 6765);

    std::vector<std::vector<long long>> memo(17, std::vector<long long>(17, 0));
    assert(caminos(16, 16, memo) == 601'080'390);   // C(32,16)
    std::cout << "funciones: todas las comprobaciones superadas\n";
}
