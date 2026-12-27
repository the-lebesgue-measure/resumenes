// Capítulo 8: errores.
// Aserciones (de compilación y de ejecución), excepciones y su jerarquía, noexcept,
// garantía fuerte y errores como valores con std::optional y std::expected.
#include <cassert>
#include <charconv>
#include <cmath>
#include <expected>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

double raiz(double x) {
    if (x < 0) throw std::domain_error("raíz de un número negativo");
    return std::sqrt(x);
}

// Error propio derivado de la jerarquía estándar.
class ErrorConvergencia : public std::runtime_error {
public:
    int iteraciones;
    ErrorConvergencia(int it) : std::runtime_error("no converge"), iteraciones{it} {}
};

double newton_raiz(double a, int max_it) {
    double x = a;
    for (int i = 0; i < max_it; ++i) {
        double nx = 0.5 * (x + a / x);
        if (std::abs(nx - x) < 1e-15 * nx) return nx;
        x = nx;
    }
    throw ErrorConvergencia(max_it);
}

// Error como valor: std::optional cuando la ausencia basta.
std::optional<std::size_t> busca(const std::vector<int>& v, int x) {
    for (std::size_t i = 0; i < v.size(); ++i) if (v[i] == x) return i;
    return std::nullopt;
}

// std::expected cuando hay que explicar el error (C++23).
std::expected<int, std::string> a_entero(std::string_view s) {
    int r{};
    auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), r);
    if (ec == std::errc::invalid_argument) return std::unexpected("no es un número: " + std::string(s));
    if (ec == std::errc::result_out_of_range) return std::unexpected("fuera de rango");
    if (p != s.data() + s.size()) return std::unexpected("caracteres sobrantes");
    return r;
}

// Garantía fuerte: si algo falla, el vector no cambia.
void inserta_todos_o_ninguno(std::vector<int>& v, const std::vector<std::string>& textos) {
    std::vector<int> nuevo = v;                    // se trabaja sobre una copia
    for (const auto& t : textos) {
        auto r = a_entero(t);
        if (!r) throw std::invalid_argument(r.error());
        nuevo.push_back(*r);
    }
    v.swap(nuevo);                                 // confirmación sin excepciones
}

void no_lanza() noexcept {}

int main() {
    static_assert(sizeof(double) == 8, "se supone IEEE 754 de 64 bits");

    bool capturada = false;
    try {
        raiz(-1);
    } catch (const std::logic_error& e) {          // domain_error deriva de logic_error
        capturada = std::string(e.what()).find("negativo") != std::string::npos;
    }
    assert(capturada);

    try {
        newton_raiz(2.0, 2);
        assert(false);
    } catch (const ErrorConvergencia& e) {
        assert(e.iteraciones == 2);
    }
    assert(std::abs(newton_raiz(2.0, 100) - std::sqrt(2.0)) < 1e-15);

    // Relanzar y excepciones anidadas.
    try {
        try { raiz(-4); } catch (...) { std::throw_with_nested(std::runtime_error("cálculo fallido")); }
    } catch (const std::runtime_error& e) {
        bool interna = false;
        try { std::rethrow_if_nested(e); } catch (const std::domain_error&) { interna = true; }
        assert(interna);
    }

    static_assert(noexcept(no_lanza()) && !noexcept(raiz(1.0)));

    std::vector<int> v{1, 2, 3};
    assert(*busca(v, 2) == 1 && !busca(v, 9));
    assert(a_entero("123").value() == 123);
    assert(a_entero("12a").error() == "caracteres sobrantes");
    assert(a_entero("x").error().starts_with("no es"));
    assert(a_entero("99999999999").error() == "fuera de rango");
    auto doble = a_entero("21").transform([](int x) { return 2 * x; });
    assert(doble.value() == 42);

    std::vector<int> datos{1};
    try { inserta_todos_o_ninguno(datos, {"2", "tres", "4"}); } catch (const std::invalid_argument&) {}
    assert(datos.size() == 1);                     // garantía fuerte: sin cambios
    inserta_todos_o_ninguno(datos, {"2", "3"});
    assert((datos == std::vector<int>{1, 2, 3}));
    std::cout << "errores: todas las comprobaciones superadas\n";
}
