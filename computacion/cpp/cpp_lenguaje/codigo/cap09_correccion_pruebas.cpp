// Capítulo 9: corrección, pruebas y práctica profesional.
// - Cuantificadores como reducciones (all_of/any_of) con invariantes de bucle.
// - Dos algoritmos derivados para el producto matriz--vector (por filas y por columnas).
// - Un mini marco de pruebas al estilo de Catch2: casos registrados, REQUIRE, Approx y
//   comprobación de excepciones, con desarrollo guiado por pruebas de las raíces de una cuadrática.
#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// ---- Mini marco de pruebas ----
struct Caso { std::string nombre; std::function<void()> cuerpo; };
std::vector<Caso>& registro() { static std::vector<Caso> r; return r; }
struct Registra { Registra(std::string n, std::function<void()> f) { registro().push_back({std::move(n), std::move(f)}); } };
struct FalloPrueba : std::runtime_error { using std::runtime_error::runtime_error; };

#define CONCAT2(a, b) a##b
#define CONCAT(a, b) CONCAT2(a, b)
#define TEST_CASE(nombre)                                            \
    static void CONCAT(prueba_, __LINE__)();                         \
    static Registra CONCAT(reg_, __LINE__){nombre, CONCAT(prueba_, __LINE__)}; \
    static void CONCAT(prueba_, __LINE__)()
#define REQUIRE(cond) \
    do { if (!(cond)) throw FalloPrueba(std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": " #cond); } while (0)
#define REQUIRE_THROWS(expr)                                    \
    do { bool lanzo_ = false; try { (void)(expr); } catch (...) { lanzo_ = true; } REQUIRE(lanzo_); } while (0)

struct Approx {                                   // error relativo, o absoluto con margin()
    double v, eps = 1e-12, marg = 0;
    explicit Approx(double x) : v{x} {}
    Approx& margin(double m) { marg = m; return *this; }
    friend bool operator==(double x, const Approx& a) {
        return std::abs(x - a.v) <= std::max(a.marg, a.eps * std::max(std::abs(x), std::abs(a.v)));
    }
};

// ---- Código bajo prueba ----
bool es_primo(int n) {             // para todo 2 <= f < n: f no divide a n  (reducción "y")
    if (n < 2) return false;
    return std::ranges::none_of(std::views::iota(2, n), [n](int f) { return n % f == 0; });
}

using Matriz = std::vector<std::vector<double>>;
std::vector<double> matvec_filas(const Matriz& A, const std::vector<double>& x) {
    std::vector<double> y(A.size(), 0.0);
    for (std::size_t i = 0; i < A.size(); ++i)       // invariante: y[0..i) correctos
        for (std::size_t j = 0; j < x.size(); ++j) y[i] += A[i][j] * x[j];
    return y;
}
std::vector<double> matvec_columnas(const Matriz& A, const std::vector<double>& x) {
    std::vector<double> y(A.size(), 0.0);
    for (std::size_t j = 0; j < x.size(); ++j)       // invariante: y = A[:,0..j) x[0..j)
        for (std::size_t i = 0; i < A.size(); ++i) y[i] += A[i][j] * x[j];
    return y;
}

struct Cuadratica { double a, b, c; };
double discriminante(Cuadratica q) { return q.b * q.b - 4 * q.a * q.c; }
using Raices = std::variant<std::monostate, double, std::pair<double, double>>;
Raices raices(Cuadratica q) {
    if (q.a == 0) throw std::invalid_argument("no es cuadrática");
    double d = discriminante(q);
    if (d < 0) return std::monostate{};
    if (d == 0) return -q.b / (2 * q.a);
    double s = std::sqrt(d);
    return std::pair{(-q.b - s) / (2 * q.a), (-q.b + s) / (2 * q.a)};
}

// ---- Pruebas ----
TEST_CASE("primos") {
    REQUIRE(es_primo(2) && es_primo(97));
    REQUIRE(!es_primo(1) && !es_primo(91));
    REQUIRE(std::ranges::count_if(std::views::iota(1, 100), es_primo) == 25);
}
TEST_CASE("producto matriz-vector: las dos derivaciones coinciden") {
    Matriz A{{1, 2, 3}, {4, 5, 6}};
    std::vector<double> x{1, 0, -1};
    REQUIRE((matvec_filas(A, x) == std::vector<double>{-2, -2}));
    REQUIRE(matvec_filas(A, x) == matvec_columnas(A, x));
}
TEST_CASE("discriminante") {
    REQUIRE(discriminante({1, 1.5, -1}) == Approx(6.25));
    REQUIRE(discriminante({.1, .1, .1 * .5}) == Approx(-.01));
    REQUIRE(discriminante({.1, .1, .1 * .5}) != -.01);      // sin Approx falla por redondeo
}
TEST_CASE("raíces") {
    REQUIRE(std::holds_alternative<std::monostate>(raices({1, 0, 1})));
    REQUIRE(std::get<double>(raices({1, -2, 1})) == Approx(1.0));
    auto [r1, r2] = std::get<std::pair<double, double>>(raices({1, -3, 2}));
    REQUIRE(r1 == Approx(1.0) && r2 == Approx(2.0));
    REQUIRE(r1 * r2 - 2.0 == Approx(0.0).margin(1e-12));
    REQUIRE_THROWS(raices({0, 1, 1}));
}

int main() {
    int fallos = 0;
    for (const auto& c : registro()) {
        try { c.cuerpo(); std::cout << "[ok]    " << c.nombre << "\n"; }
        catch (const FalloPrueba& e) { ++fallos; std::cout << "[FALLO] " << c.nombre << " -- " << e.what() << "\n"; }
    }
    std::cout << registro().size() - fallos << "/" << registro().size() << " casos superados\n";
    return fallos == 0 ? 0 : 1;
}
