// Capítulo 3: clases.
// Constructores, invariantes, métodos const, miembros estáticos, operadores,
// comparación de tres vías, herencia, funciones virtuales y destructor virtual.
#include <cassert>
#include <compare>
#include <iostream>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <vector>

// Fracción con invariante: denominador positivo y fracción irreducible.
class Fraccion {
    long long n_, d_;
    void normaliza() {
        if (d_ == 0) throw std::invalid_argument("denominador nulo");
        if (d_ < 0) { n_ = -n_; d_ = -d_; }
        long long g = std::gcd(n_, d_);
        n_ /= g; d_ /= g;
    }
public:
    static inline int creadas = 0;                  // miembro estático
    Fraccion(long long n = 0, long long d = 1) : n_{n}, d_{d} { normaliza(); ++creadas; }
    long long num() const { return n_; }            // métodos const
    long long den() const { return d_; }
    Fraccion& operator+=(const Fraccion& o) { n_ = n_ * o.d_ + o.n_ * d_; d_ *= o.d_; normaliza(); return *this; }
    friend Fraccion operator+(Fraccion a, const Fraccion& b) { return a += b; }
    friend Fraccion operator*(const Fraccion& a, const Fraccion& b) { return {a.n_ * b.n_, a.d_ * b.d_}; }
    friend bool operator==(const Fraccion&, const Fraccion&) = default;
    friend std::strong_ordering operator<=>(const Fraccion& a, const Fraccion& b) {
        return a.n_ * b.d_ <=> b.n_ * a.d_;
    }
    friend std::ostream& operator<<(std::ostream& os, const Fraccion& f) { return os << f.n_ << '/' << f.d_; }
};

// Jerarquía con destructor virtual.
class Figura {
public:
    virtual ~Figura() = default;
    virtual double area() const = 0;
    virtual const char* nombre() const { return "figura"; }
};
class Rectangulo : public Figura {
protected:
    double a, b;
public:
    Rectangulo(double a, double b) : a{a}, b{b} {}
    double area() const override { return a * b; }
    const char* nombre() const override { return "rectángulo"; }
};
class Cuadrado final : public Rectangulo {
public:
    explicit Cuadrado(double l) : Rectangulo(l, l) {}
    const char* nombre() const override { return "cuadrado"; }
};

int destruidos = 0;
struct Base { virtual ~Base() = default; };
struct Derivada : Base { ~Derivada() override { ++destruidos; } };

int main() {
    Fraccion a{1, 2}, b{1, 3};
    assert((a + b == Fraccion{5, 6}));
    assert((Fraccion{2, -4} == Fraccion{-1, 2}));    // invariante normalizado
    assert(a > b && b < a && (a <=> a) == 0);
    assert((a * b).den() == 6);
    bool lanzo = false;
    try { Fraccion mala{1, 0}; } catch (const std::invalid_argument&) { lanzo = true; }
    assert(lanzo);
    assert(Fraccion::creadas > 0);

    std::vector<std::unique_ptr<Figura>> figuras;
    figuras.push_back(std::make_unique<Rectangulo>(2, 3));
    figuras.push_back(std::make_unique<Cuadrado>(4));
    double total = 0;
    for (const auto& f : figuras) total += f->area();     // despacho dinámico
    assert(total == 22);
    assert(std::string(figuras[1]->nombre()) == "cuadrado");

    // Sin destructor virtual en Base, este delete sería comportamiento indefinido.
    { std::unique_ptr<Base> p = std::make_unique<Derivada>(); }
    assert(destruidos == 1);

    // Rebanado: copiar un derivado en un objeto base pierde la parte derivada.
    Cuadrado c{5};
    Rectangulo r = c;
    assert(std::string(r.nombre()) == "rectángulo");
    std::cout << "clases: " << a << " + " << b << " = " << a + b << "\n";
}
