// Capítulo 4: componentes genéricos (Alexandrescu, caps. 4--11).
// Asignador de objetos pequeños (bloque fijo), funtor generalizado con ligado y encadenado,
// singleton de Meyers, puntero inteligente con política de propiedad, fábrica de objetos
// y multimétodos (doble despacho) mediante tabla de funciones.
#include <cassert>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <utility>
#include <vector>

// ---- Asignador de bloques de tamaño fijo: lista libre dentro de un trozo de memoria ----
class AsignadorFijo {
    std::size_t tam;
    std::vector<std::unique_ptr<std::byte[]>> trozos;
    void* libre = nullptr;
    void nuevo_trozo(std::size_t n) {
        trozos.push_back(std::make_unique<std::byte[]>(tam * n));
        std::byte* p = trozos.back().get();
        for (std::size_t i = 0; i < n; ++i) {               // enlaza los bloques libres
            void* sig = (i + 1 < n) ? p + (i + 1) * tam : libre;
            *reinterpret_cast<void**>(p + i * tam) = sig;
        }
        libre = p;
    }
public:
    explicit AsignadorFijo(std::size_t t) : tam{std::max(t, sizeof(void*))} {}
    void* asigna() {
        if (!libre) nuevo_trozo(256);
        void* p = libre;
        libre = *static_cast<void**>(p);
        return p;
    }
    void libera(void* p) { *static_cast<void**>(p) = libre; libre = p; }
    std::size_t trozos_usados() const { return trozos.size(); }
};

// ---- Funtor generalizado: std::function, ligado del primer argumento y encadenado ----
template <typename R, typename A, typename... Resto>
std::function<R(Resto...)> liga_primero(std::function<R(A, Resto...)> f, A a) {
    return [f, a](Resto... r) { return f(a, r...); };
}
template <typename F, typename G>
auto encadena(F f, G g) { return [f, g](auto&&... a) { f(a...); return g(a...); }; }

// ---- Singleton de Meyers: inicialización perezosa y segura con hilos ----
class Registro {
    std::vector<std::string> lineas;
    Registro() = default;
public:
    Registro(const Registro&) = delete;
    static Registro& instancia() { static Registro r; return r; }
    void escribe(std::string s) { lineas.push_back(std::move(s)); }
    std::size_t tamano() const { return lineas.size(); }
};

// ---- Puntero inteligente con política de propiedad ----
template <typename T>
struct CopiaProfunda {
    static T* clona(T* p) { return p ? new T(*p) : nullptr; }
};
template <typename T>
struct NoCopiable;                                         // sin definición: copiar no compila
template <typename T, template <class> class Propiedad>
class Inteligente {
    T* p;
public:
    explicit Inteligente(T* x = nullptr) : p{x} {}
    Inteligente(const Inteligente& o) : p{Propiedad<T>::clona(o.p)} {}
    Inteligente& operator=(Inteligente o) noexcept { std::swap(p, o.p); return *this; }
    ~Inteligente() { delete p; }
    T& operator*() const { return *p; }
};

// ---- Fábrica de objetos ----
struct Forma { virtual ~Forma() = default; virtual std::string nombre() const = 0; };
struct Circulo : Forma { std::string nombre() const override { return "círculo"; } };
struct Cuadrado : Forma { std::string nombre() const override { return "cuadrado"; } };
template <typename Base, typename Id = std::string>
class Fabrica {
    std::map<Id, std::function<std::unique_ptr<Base>()>> creadores;
public:
    bool registra(const Id& id, std::function<std::unique_ptr<Base>()> c) { return creadores.emplace(id, std::move(c)).second; }
    std::unique_ptr<Base> crea(const Id& id) const {
        auto it = creadores.find(id);
        if (it == creadores.end()) throw std::out_of_range("tipo desconocido: " + id);
        return it->second();
    }
};

// ---- Multimétodos: despacho doble por tabla indexada por los tipos dinámicos ----
class DespachadorColisiones {
    std::map<std::pair<std::type_index, std::type_index>, std::function<std::string(Forma&, Forma&)>> tabla;
public:
    template <typename A, typename B>
    void anade(std::function<std::string(A&, B&)> f, bool simetrico = true) {
        tabla[{typeid(A), typeid(B)}] = [f](Forma& a, Forma& b) { return f(static_cast<A&>(a), static_cast<B&>(b)); };
        if (simetrico)
            tabla[{typeid(B), typeid(A)}] = [f](Forma& b, Forma& a) { return f(static_cast<A&>(a), static_cast<B&>(b)); };
    }
    std::string choca(Forma& a, Forma& b) const { return tabla.at({typeid(a), typeid(b)})(a, b); }
};

int main() {
    AsignadorFijo pool(sizeof(double));
    std::vector<void*> ps;
    for (int i = 0; i < 1000; ++i) ps.push_back(pool.asigna());
    for (void* p : ps) pool.libera(p);
    for (int i = 0; i < 1000; ++i) (void)pool.asigna();         // reutiliza: no pide trozos nuevos
    assert(pool.trozos_usados() == 4);

    std::function<double(double, double)> potencia = [](double b, double e) { return std::pow(b, e); };
    auto dos_a_la = liga_primero(potencia, 2.0);
    assert(dos_a_la(10) == 1024);
    int llamadas = 0;
    auto cadena = encadena([&](int) { ++llamadas; }, [&](int x) { ++llamadas; return x * 2; });
    assert(cadena(4) == 8 && llamadas == 2);

    Registro::instancia().escribe("inicio");
    Registro::instancia().escribe("fin");
    assert(&Registro::instancia() == &Registro::instancia() && Registro::instancia().tamano() == 2);

    Inteligente<std::string, CopiaProfunda> s1(new std::string("hola"));
    auto s2 = s1;
    *s2 += "!";
    assert(*s1 == "hola" && *s2 == "hola!");

    Fabrica<Forma> fab;
    assert(fab.registra("círculo", [] { return std::make_unique<Circulo>(); }));
    assert(!fab.registra("círculo", [] { return std::make_unique<Circulo>(); }));
    fab.registra("cuadrado", [] { return std::make_unique<Cuadrado>(); });
    assert(fab.crea("cuadrado")->nombre() == "cuadrado");

    DespachadorColisiones d;
    d.anade<Circulo, Cuadrado>([](Circulo&, Cuadrado&) { return std::string("círculo-cuadrado"); });
    d.anade<Circulo, Circulo>([](Circulo&, Circulo&) { return std::string("círculo-círculo"); });
    auto c = fab.crea("círculo"), q = fab.crea("cuadrado");
    assert(d.choca(*c, *q) == "círculo-cuadrado" && d.choca(*q, *c) == "círculo-cuadrado");
    assert(d.choca(*c, *c) == "círculo-círculo");
    std::cout << "componentes: todas las comprobaciones superadas\n";
}
