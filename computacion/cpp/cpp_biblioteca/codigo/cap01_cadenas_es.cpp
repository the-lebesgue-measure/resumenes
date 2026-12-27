// Capítulo 1: cadenas y entrada/salida.
// std::string, conversiones, string_view, flujos de cadena, expresiones regulares,
// std::format, manipuladores, ficheros, operador << propio y sistema de ficheros.
#include <cassert>
#include <charconv>
#include <filesystem>
#include <format>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

struct Punto { double x, y; };
std::ostream& operator<<(std::ostream& os, const Punto& p) { return os << '(' << p.x << ", " << p.y << ')'; }
template <>
struct std::formatter<Punto> : std::formatter<double> {
    auto format(const Punto& p, std::format_context& ctx) const {
        auto out = std::format_to(ctx.out(), "(");
        out = std::formatter<double>::format(p.x, ctx);
        out = std::format_to(out, ", ");
        ctx.advance_to(out);
        out = std::formatter<double>::format(p.y, ctx);
        return std::format_to(out, ")");
    }
};

std::vector<std::string_view> divide(std::string_view s, char sep) {   // sin copias
    std::vector<std::string_view> r;
    while (true) {
        auto p = s.find(sep);
        r.push_back(s.substr(0, p));
        if (p == std::string_view::npos) return r;
        s.remove_prefix(p + 1);
    }
}

int main() {
    // std::string.
    std::string s = "Hola, mundo";
    s += "!";
    assert(s.size() == 12 && s.find("mundo") == 6 && s.substr(0, 4) == "Hola");
    s.replace(6, 5, "C++");
    assert(s == "Hola, C++!" && s.starts_with("Hola") && s.contains("C++"));

    // Conversiones.
    assert(std::stoi("42") == 42 && std::to_string(3) == "3");
    double d{};
    std::string_view num = "2.5e3";
    auto [ptr, ec] = std::from_chars(num.data(), num.data() + num.size(), d);
    assert(ec == std::errc{} && d == 2500.0);
    char buf[32];
    auto res = std::to_chars(buf, buf + sizeof buf, 0.1);          // representación más corta exacta
    assert(std::string_view(buf, res.ptr) == "0.1");

    // string_view.
    auto campos = divide("a,b,,c", ',');
    assert(campos.size() == 4 && campos[2].empty() && campos[3] == "c");

    // Flujos de cadena.
    std::istringstream in("3 1.5 hola");
    int n; double x; std::string w;
    in >> n >> x >> w;
    assert(n == 3 && x == 1.5 && w == "hola");
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << std::setw(8) << 3.14159 << '|' << std::hex << 255;
    assert(out.str() == "   3.142|ff");

    // Expresiones regulares.
    std::regex fecha(R"((\d{4})-(\d{2})-(\d{2}))");
    std::smatch m;
    std::string texto = "Entrega: 2026-12-15.";
    assert(std::regex_search(texto, m, fecha) && m[1] == "2026" && m[3] == "15");
    assert(std::regex_replace(texto, fecha, "$3/$2/$1") == "Entrega: 15/12/2026.");

    // std::format.
    assert(std::format("{:>6.2f}|{:<4}|{:#x}|{:+}", 3.14159, "ab", 255, 7) == "  3.14|ab  |0xff|+7");
    assert(std::format("{:.1f}", Punto{1, 2.25}) == "(1.0, 2.2)");
    std::ostringstream op;
    op << Punto{1, 2};
    assert(op.str() == "(1, 2)");

    // Ficheros y sistema de ficheros.
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "resumen_cpp_demo";
    fs::create_directories(dir);
    fs::path f = dir / "datos.txt";
    {
        std::ofstream o(f);
        for (int i = 1; i <= 3; ++i) o << i << ' ' << i * i << '\n';
    }
    std::ifstream i2(f);
    int a, b, suma = 0;
    while (i2 >> a >> b) suma += b;
    assert(suma == 14);
    assert(fs::exists(f) && fs::file_size(f) > 0 && f.extension() == ".txt");
    i2.close();
    fs::remove_all(dir);                     // limpia el directorio temporal creado aquí
    assert(!fs::exists(dir));
    std::cout << std::format("cadenas y E/S: {} las comprobaciones superadas\n", "todas");
}
