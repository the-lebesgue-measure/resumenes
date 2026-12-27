// Capítulo 6: patrones de comportamiento (Gamma et al.) y diseño multiparadigma.
// Cadena de responsabilidad, orden con deshacer, intérprete, observador, estado,
// estrategia, método plantilla, recuerdo, visitante (clásico y con std::variant) y borrado de tipos.
#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stack>
#include <string>
#include <variant>
#include <vector>

// ---- Cadena de responsabilidad ----
struct Manejador {
    std::unique_ptr<Manejador> siguiente;
    virtual ~Manejador() = default;
    virtual std::string maneja(int importe) { return siguiente ? siguiente->maneja(importe) : "rechazado"; }
};
struct Empleado : Manejador { std::string maneja(int x) override { return x <= 100 ? "empleado" : Manejador::maneja(x); } };
struct Jefe : Manejador { std::string maneja(int x) override { return x <= 1000 ? "jefe" : Manejador::maneja(x); } };

// ---- Orden con deshacer + Recuerdo ----
struct Editor {
    std::string texto;
    struct Recuerdo { std::string estado; };
    Recuerdo guarda() const { return {texto}; }
    void restaura(const Recuerdo& r) { texto = r.estado; }
};
struct Orden {
    virtual ~Orden() = default;
    virtual void ejecuta() = 0;
    virtual void deshace() = 0;
};
class Escribe : public Orden {
    Editor& e;
    std::string s;
    Editor::Recuerdo antes;
public:
    Escribe(Editor& ed, std::string x) : e{ed}, s{std::move(x)} {}
    void ejecuta() override { antes = e.guarda(); e.texto += s; }
    void deshace() override { e.restaura(antes); }
};

// ---- Intérprete: gramática de expresiones aritméticas como árbol de clases ----
struct Expr { virtual ~Expr() = default; virtual double eval(const std::map<char, double>& ctx) const = 0; };
struct Num : Expr { double v; explicit Num(double x) : v{x} {} double eval(const std::map<char, double>&) const override { return v; } };
struct Var : Expr { char n; explicit Var(char c) : n{c} {} double eval(const std::map<char, double>& c) const override { return c.at(n); } };
struct Suma : Expr {
    std::unique_ptr<Expr> a, b;
    Suma(std::unique_ptr<Expr> x, std::unique_ptr<Expr> y) : a{std::move(x)}, b{std::move(y)} {}
    double eval(const std::map<char, double>& c) const override { return a->eval(c) + b->eval(c); }
};

// ---- Observador ----
template <typename... Args>
class Senal {
    std::vector<std::function<void(Args...)>> obs;
public:
    void conecta(std::function<void(Args...)> f) { obs.push_back(std::move(f)); }
    void emite(Args... a) const { for (auto& f : obs) f(a...); }
};

// ---- Estado ----
class Conexion {
    struct Estado { virtual ~Estado() = default; virtual std::unique_ptr<Estado> abre() = 0; virtual std::string nombre() const = 0; };
    struct Abierta : Estado { std::unique_ptr<Estado> abre() override { return std::make_unique<Abierta>(); } std::string nombre() const override { return "abierta"; } };
    struct Cerrada : Estado { std::unique_ptr<Estado> abre() override { return std::make_unique<Abierta>(); } std::string nombre() const override { return "cerrada"; } };
    std::unique_ptr<Estado> e = std::make_unique<Cerrada>();
public:
    void abre() { e = e->abre(); }
    std::string estado() const { return e->nombre(); }
};

// ---- Método plantilla + estrategia ----
class Informe {                                  // esqueleto fijo, pasos variables
public:
    virtual ~Informe() = default;
    std::string genera() const { return cabecera() + cuerpo() + "fin"; }
protected:
    virtual std::string cabecera() const { return "[informe] "; }
    virtual std::string cuerpo() const = 0;
};
struct InformeVentas : Informe { std::string cuerpo() const override { return "ventas: 10; "; } };

class Ordenador {                                // estrategia como objeto función
    std::function<bool(int, int)> criterio;
public:
    explicit Ordenador(std::function<bool(int, int)> c) : criterio{std::move(c)} {}
    void ordena(std::vector<int>& v) const { std::sort(v.begin(), v.end(), criterio); }
};

// ---- Visitante: con std::variant las operaciones se añaden sin tocar los tipos ----
struct Circulo { double r; };
struct Rect { double a, b; };
using Figura = std::variant<Circulo, Rect>;
struct Area {
    double operator()(const Circulo& c) const { return 3.0 * c.r * c.r; }
    double operator()(const Rect& r) const { return r.a * r.b; }
};

// ---- Borrado de tipos: polimorfismo por valor sin herencia en los tipos de usuario ----
class Dibujable {
    struct Concepto { virtual ~Concepto() = default; virtual std::string dibuja() const = 0; virtual std::unique_ptr<Concepto> clona() const = 0; };
    template <typename T>
    struct Modelo : Concepto {
        T x;
        explicit Modelo(T v) : x{std::move(v)} {}
        std::string dibuja() const override { return x.dibuja(); }
        std::unique_ptr<Concepto> clona() const override { return std::make_unique<Modelo>(x); }
    };
    std::unique_ptr<Concepto> p;
public:
    template <typename T>
    Dibujable(T x) : p{std::make_unique<Modelo<T>>(std::move(x))} {}
    Dibujable(const Dibujable& o) : p{o.p->clona()} {}
    std::string dibuja() const { return p->dibuja(); }
};
struct Estrella { std::string dibuja() const { return "*"; } };
struct Luna { std::string dibuja() const { return ")"; } };

int main() {
    auto cadena = std::make_unique<Empleado>();
    cadena->siguiente = std::make_unique<Jefe>();
    assert(cadena->maneja(50) == "empleado" && cadena->maneja(500) == "jefe" && cadena->maneja(5000) == "rechazado");

    Editor ed;
    std::stack<std::unique_ptr<Orden>> historia;
    for (std::string s : {"hola", " ", "mundo"}) {
        historia.push(std::make_unique<Escribe>(ed, s));
        historia.top()->ejecuta();
    }
    assert(ed.texto == "hola mundo");
    historia.top()->deshace();
    historia.pop();
    assert(ed.texto == "hola ");

    Suma e{std::make_unique<Var>('x'), std::make_unique<Suma>(std::make_unique<Num>(2), std::make_unique<Var>('y'))};
    assert(e.eval({{'x', 1}, {'y', 4}}) == 7);

    Senal<int> cambio;
    int suma = 0, avisos = 0;
    cambio.conecta([&](int v) { suma += v; });
    cambio.conecta([&](int) { ++avisos; });
    cambio.emite(3);
    cambio.emite(4);
    assert(suma == 7 && avisos == 2);

    Conexion c;
    assert(c.estado() == "cerrada");
    c.abre();
    assert(c.estado() == "abierta");

    assert(InformeVentas{}.genera() == "[informe] ventas: 10; fin");
    std::vector<int> v{3, 1, 2};
    Ordenador(std::greater<>{}).ordena(v);
    assert((v == std::vector<int>{3, 2, 1}));

    std::vector<Figura> figs{Circulo{1}, Rect{2, 3}};
    double total = 0;
    for (auto& f : figs) total += std::visit(Area{}, f);
    assert(total == 9);

    std::vector<Dibujable> cielo{Estrella{}, Luna{}, Estrella{}};
    std::string s;
    for (auto& d : cielo) s += d.dibuja();
    assert(s == "*)*");
    std::cout << "patrones de comportamiento: todas las comprobaciones superadas\n";
}
