// Capítulo 5: patrones de creación y de estructura (Gamma et al.).
// Fábrica abstracta, constructor (builder), método de fabricación, prototipo,
// adaptador, puente, compuesto, decorador, fachada, peso ligero y apoderado.
#include <cassert>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

// ---- Fábrica abstracta: familias de productos coherentes ----
struct Boton { virtual ~Boton() = default; virtual std::string pinta() const = 0; };
struct Ventana { virtual ~Ventana() = default; virtual std::string pinta() const = 0; };
struct FabricaGUI {
    virtual ~FabricaGUI() = default;
    virtual std::unique_ptr<Boton> boton() const = 0;
    virtual std::unique_ptr<Ventana> ventana() const = 0;
};
struct BotonOscuro : Boton { std::string pinta() const override { return "botón oscuro"; } };
struct VentanaOscura : Ventana { std::string pinta() const override { return "ventana oscura"; } };
struct FabricaOscura : FabricaGUI {
    std::unique_ptr<Boton> boton() const override { return std::make_unique<BotonOscuro>(); }
    std::unique_ptr<Ventana> ventana() const override { return std::make_unique<VentanaOscura>(); }
};

// ---- Constructor: separa la construcción paso a paso de la representación ----
class Consulta {
    std::string tabla, filtro;
    int limite = -1;
public:
    class Constructor {
        std::unique_ptr<Consulta> c = std::make_unique<Consulta>();
    public:
        Constructor& desde(std::string t) { c->tabla = std::move(t); return *this; }
        Constructor& donde(std::string f) { c->filtro = std::move(f); return *this; }
        Constructor& limita(int n) { c->limite = n; return *this; }
        Consulta construye() { return std::move(*c); }
    };
    std::string sql() const {
        std::string s = "SELECT * FROM " + tabla;
        if (!filtro.empty()) s += " WHERE " + filtro;
        if (limite >= 0) s += " LIMIT " + std::to_string(limite);
        return s;
    }
};

// ---- Prototipo: clonar en vez de construir ----
struct Celula {
    virtual ~Celula() = default;
    virtual std::unique_ptr<Celula> clona() const = 0;
    int generacion = 0;
};
struct Ameba : Celula { std::unique_ptr<Celula> clona() const override { auto c = std::make_unique<Ameba>(*this); ++c->generacion; return c; } };

// ---- Adaptador: interfaz antigua -> interfaz esperada ----
struct TermometroFahrenheit { double lee_f() const { return 212.0; } };
struct Termometro { virtual ~Termometro() = default; virtual double celsius() const = 0; };
class AdaptadorTermometro : public Termometro {
    TermometroFahrenheit t;
public:
    double celsius() const override { return (t.lee_f() - 32) * 5 / 9; }
};

// ---- Puente: abstracción y abstracción de implementación varían por separado ----
struct Dibujo { virtual ~Dibujo() = default; virtual std::string linea(int x0, int x1) const = 0; };
struct DibujoTexto : Dibujo { std::string linea(int a, int b) const override { return std::string(static_cast<std::size_t>(b - a), '-'); } };
class FiguraPuente {
protected:
    std::shared_ptr<Dibujo> imp;
public:
    explicit FiguraPuente(std::shared_ptr<Dibujo> d) : imp{std::move(d)} {}
    virtual ~FiguraPuente() = default;
    virtual std::string dibuja() const = 0;
};
struct Segmento : FiguraPuente {
    using FiguraPuente::FiguraPuente;
    std::string dibuja() const override { return imp->linea(0, 5); }
};

// ---- Compuesto: parte--todo tratado uniformemente ----
struct Componente { virtual ~Componente() = default; virtual double precio() const = 0; };
struct Pieza : Componente { double p; explicit Pieza(double x) : p{x} {} double precio() const override { return p; } };
struct Montaje : Componente {
    std::vector<std::unique_ptr<Componente>> hijos;
    double precio() const override { double s = 0; for (auto& h : hijos) s += h->precio(); return s; }
};

// ---- Decorador: añade responsabilidades envolviendo ----
struct Texto { virtual ~Texto() = default; virtual std::string str() const = 0; };
struct Plano : Texto { std::string s; explicit Plano(std::string x) : s{std::move(x)} {} std::string str() const override { return s; } };
struct Negrita : Texto {
    std::unique_ptr<Texto> t;
    explicit Negrita(std::unique_ptr<Texto> x) : t{std::move(x)} {}
    std::string str() const override { return "**" + t->str() + "**"; }
};

// ---- Peso ligero: compartir el estado intrínseco ----
class FabricaGlifos {
    std::map<char, std::shared_ptr<const std::string>> cache;
public:
    std::shared_ptr<const std::string> glifo(char c) {
        auto& g = cache[c];
        if (!g) g = std::make_shared<const std::string>("glifo(" + std::string(1, c) + ")");
        return g;
    }
    std::size_t distintos() const { return cache.size(); }
};

// ---- Apoderado virtual: carga perezosa ----
class ImagenPerezosa {
    mutable std::unique_ptr<std::string> real;
    std::string fichero;
public:
    static inline int cargas = 0;
    explicit ImagenPerezosa(std::string f) : fichero{std::move(f)} {}
    const std::string& datos() const {
        if (!real) { real = std::make_unique<std::string>("píxeles de " + fichero); ++cargas; }
        return *real;
    }
};

// ---- Fachada: interfaz simple sobre un subsistema ----
struct Compilador {
    static std::string compila(const std::string& fuente) {
        std::string tokens = "tokens(" + fuente + ")";              // léxico
        std::string arbol = "árbol(" + tokens + ")";                 // sintáctico
        return "código(" + arbol + ")";                              // generación
    }
};

int main() {
    std::unique_ptr<FabricaGUI> f = std::make_unique<FabricaOscura>();
    assert(f->boton()->pinta() == "botón oscuro" && f->ventana()->pinta() == "ventana oscura");

    auto q = Consulta::Constructor{}.desde("clientes").donde("edad > 30").limita(10).construye();
    assert(q.sql() == "SELECT * FROM clientes WHERE edad > 30 LIMIT 10");

    Ameba a;
    auto b = a.clona(), c = b->clona();
    assert(c->generacion == 2);

    AdaptadorTermometro t;
    assert(t.celsius() == 100.0);

    Segmento s{std::make_shared<DibujoTexto>()};
    assert(s.dibuja() == "-----");

    auto m = std::make_unique<Montaje>();
    m->hijos.push_back(std::make_unique<Pieza>(10));
    auto sub = std::make_unique<Montaje>();
    sub->hijos.push_back(std::make_unique<Pieza>(2.5));
    sub->hijos.push_back(std::make_unique<Pieza>(2.5));
    m->hijos.push_back(std::move(sub));
    assert(m->precio() == 15);

    Negrita n{std::make_unique<Negrita>(std::make_unique<Plano>("hola"))};
    assert(n.str() == "****hola****");

    FabricaGlifos fg;
    std::string texto = "abracadabra";
    std::vector<std::shared_ptr<const std::string>> doc;
    for (char ch : texto) doc.push_back(fg.glifo(ch));
    assert(fg.distintos() == 5 && doc[0] == doc[3]);

    ImagenPerezosa img("foto.png");
    assert(ImagenPerezosa::cargas == 0);
    (void)img.datos();
    (void)img.datos();
    assert(ImagenPerezosa::cargas == 1);

    assert(Compilador::compila("x") == "código(árbol(tokens(x)))");
    std::cout << "patrones de creación y estructura: todas las comprobaciones superadas\n";
}
