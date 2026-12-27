// Capítulo 4: utilidades.
// pair/tuple y enlaces estructurados, optional, expected, variant con visit, any,
// complejos, numeric_limits, números aleatorios (motores, distribuciones, semillas) y chrono.
#include <any>
#include <cassert>
#include <chrono>
#include <cmath>
#include <complex>
#include <expected>
#include <iostream>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <random>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

std::tuple<double, double, double> estadisticos(const std::vector<double>& x) {
    double m = 0, s2 = 0;
    for (double v : x) m += v;
    m /= static_cast<double>(x.size());
    for (double v : x) s2 += (v - m) * (v - m);
    return {m, s2 / static_cast<double>(x.size() - 1), static_cast<double>(x.size())};
}

template <class... Ts> struct Sobrecarga : Ts... { using Ts::operator()...; };

using Forma = std::variant<double, std::pair<double, double>>;   // círculo (radio) o rectángulo

int main() {
    auto [media, varianza, n] = estadisticos({1, 2, 3, 4});
    assert(media == 2.5 && std::abs(varianza - 5.0 / 3) < 1e-15 && n == 4);
    std::map<std::string, int> m{{"a", 1}};
    for (const auto& [clave, valor] : m) assert(clave == "a" && valor == 1);
    auto t = std::make_tuple(1, 'x', 2.5);
    assert(std::get<char>(t) == 'x' && std::get<2>(t) == 2.5);
    assert(std::tuple(1, 2) < std::tuple(1, 3));             // comparación lexicográfica

    std::optional<int> o;
    assert(!o && o.value_or(7) == 7);
    o = 5;
    assert(o.transform([](int x) { return x * 2; }) == 10);

    std::expected<double, std::string> e = std::unexpected("sin datos");
    assert(!e && e.error() == "sin datos");
    assert(e.or_else([](const std::string&) { return std::expected<double, std::string>(0.0); }).value() == 0.0);

    // variant + visit con sobrecarga de lambdas.
    std::vector<Forma> formas{1.0, std::pair{2.0, 3.0}};
    double area = 0;
    for (const auto& f : formas)
        area += std::visit(Sobrecarga{[](double r) { return std::numbers::pi * r * r; },
                                      [](std::pair<double, double> p) { return p.first * p.second; }},
                           f);
    assert(std::abs(area - (std::numbers::pi + 6)) < 1e-12);
    assert(std::holds_alternative<double>(formas[0]));

    std::any a = std::string("texto");
    assert(a.type() == typeid(std::string) && std::any_cast<std::string>(a) == "texto");
    bool fallo = false;
    try { (void)std::any_cast<int>(a); } catch (const std::bad_any_cast&) { fallo = true; }
    assert(fallo);

    // Complejos: identidad de Euler.
    using namespace std::complex_literals;
    std::complex<double> z = std::exp(1i * std::numbers::pi);
    assert(std::abs(z + 1.0) < 1e-15);
    assert(std::abs(std::sqrt(std::complex<double>(-4)) - 2i) < 1e-15);

    static_assert(std::numeric_limits<double>::max_exponent == 1024);
    static_assert(std::numeric_limits<int>::is_signed && !std::numeric_limits<unsigned>::is_signed);
    assert(std::numeric_limits<double>::has_quiet_NaN);

    // Aleatorios: misma semilla -> misma sucesión; ley de los grandes números.
    std::mt19937_64 g1(2026), g2(2026);
    std::normal_distribution<double> N(1.0, 2.0);
    std::vector<double> mu1, mu2;
    for (int i = 0; i < 5; ++i) { mu1.push_back(N(g1)); }
    N.reset();
    for (int i = 0; i < 5; ++i) { mu2.push_back(N(g2)); }
    assert(mu1 == mu2);
    double sm = 0;
    const int M = 200'000;
    for (int i = 0; i < M; ++i) sm += N(g1);
    assert(std::abs(sm / M - 1.0) < 0.05);
    std::uniform_int_distribution<int> dado(1, 6);
    std::vector<int> cuentas(7, 0);
    for (int i = 0; i < 60'000; ++i) ++cuentas[dado(g1)];
    for (int k = 1; k <= 6; ++k) assert(std::abs(cuentas[k] - 10'000) < 500);
    std::discrete_distribution<int> sesgada({1, 3});            // P(1) = 3/4
    int unos = 0;
    for (int i = 0; i < 40'000; ++i) unos += sesgada(g1);
    assert(std::abs(unos / 40'000.0 - 0.75) < 0.02);

    // chrono.
    using namespace std::chrono_literals;
    auto d = 1h + 30min;
    assert(std::chrono::duration_cast<std::chrono::minutes>(d).count() == 90);
    std::chrono::year_month_day f{std::chrono::year(2026) / 12 / 15};
    std::chrono::weekday ds{std::chrono::sys_days(f)};
    assert(ds == std::chrono::Tuesday);
    auto t0 = std::chrono::steady_clock::now();
    auto t1 = std::chrono::steady_clock::now();
    assert(t1 >= t0);                                            // reloj monótono
    std::cout << "utilidades: todas las comprobaciones superadas\n";
}
