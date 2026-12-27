// Capítulo 4: memoria.
// Referencias, unique_ptr, shared_ptr/weak_ptr y ciclos, enable_shared_from_this,
// RAII, aritmética de punteros y una implementación de juguete de un puntero compartido.
#include <cassert>
#include <cstddef>
#include <iostream>
#include <memory>
#include <utility>

int vivos = 0;
struct Recurso {
    int id;
    explicit Recurso(int i) : id{i} { ++vivos; }
    ~Recurso() { --vivos; }
};

// Nodo de una lista doble: el enlace hacia atrás es weak_ptr para no formar ciclos.
struct Nodo {
    std::shared_ptr<Nodo> siguiente;
    std::weak_ptr<Nodo> anterior;
    ~Nodo() { --vivos; }
    Nodo() { ++vivos; }
};

struct Sesion : std::enable_shared_from_this<Sesion> {
    std::shared_ptr<Sesion> yo() { return shared_from_this(); }
};

// Puntero compartido de juguete: bloque de control con contador.
template <typename T>
class Compartido {
    T* p = nullptr;
    long* cuenta = nullptr;
    void suelta() {
        if (cuenta && --*cuenta == 0) { delete p; delete cuenta; }
    }
public:
    explicit Compartido(T* x) : p{x}, cuenta{new long{1}} {}
    Compartido(const Compartido& o) : p{o.p}, cuenta{o.cuenta} { if (cuenta) ++*cuenta; }
    Compartido(Compartido&& o) noexcept : p{std::exchange(o.p, nullptr)}, cuenta{std::exchange(o.cuenta, nullptr)} {}
    Compartido& operator=(Compartido o) noexcept { std::swap(p, o.p); std::swap(cuenta, o.cuenta); return *this; }
    ~Compartido() { suelta(); }
    T& operator*() const { return *p; }
    long use_count() const { return cuenta ? *cuenta : 0; }
};

// RAII: guarda de ámbito que ejecuta una acción al salir.
template <typename F>
class AlSalir {
    F f;
public:
    explicit AlSalir(F g) : f{std::move(g)} {}
    ~AlSalir() { f(); }
    AlSalir(const AlSalir&) = delete;
    AlSalir& operator=(const AlSalir&) = delete;
};

int main() {
    // Referencias: alias de un objeto.
    int x = 1;
    int& r = x;
    r = 5;
    assert(x == 5);

    // unique_ptr: propiedad exclusiva, se mueve pero no se copia.
    {
        auto u = std::make_unique<Recurso>(1);
        auto v = std::move(u);
        assert(!u && v->id == 1 && vivos == 1);
    }
    assert(vivos == 0);

    // shared_ptr: propiedad compartida con contador.
    {
        auto s1 = std::make_shared<Recurso>(2);
        {
            auto s2 = s1;
            assert(s1.use_count() == 2);
        }
        assert(s1.use_count() == 1);
        std::weak_ptr<Recurso> w = s1;
        assert(w.lock()->id == 2);
        s1.reset();
        assert(w.expired() && vivos == 0);
    }

    // Lista doble sin fugas gracias a weak_ptr.
    {
        auto a = std::make_shared<Nodo>(), b = std::make_shared<Nodo>();
        a->siguiente = b;
        b->anterior = a;
        assert(vivos == 2);
    }
    assert(vivos == 0);

    auto s = std::make_shared<Sesion>();
    assert(s->yo().get() == s.get());     // mismo bloque de control
    assert(s.use_count() == 1);           // el temporal ya se destruyó

    // RAII.
    bool limpiado = false;
    { AlSalir g{[&] { limpiado = true; }}; }
    assert(limpiado);

    // Aritmética de punteros sobre un vector de C.
    int arr[5] = {10, 20, 30, 40, 50};
    int* p = arr;
    assert(*(p + 2) == 30 && p[4] == 50);
    std::ptrdiff_t dist = (arr + 5) - p;
    assert(dist == 5);
    const int* pc = arr;     // puntero a constante: no se puede modificar *pc
    int* const cp = arr;     // puntero constante: no se puede cambiar cp
    *cp = 11;
    assert(*pc == 11);

    // Puntero compartido de juguete.
    {
        Compartido<Recurso> c1{new Recurso(3)};
        Compartido<Recurso> c2 = c1;
        assert(c1.use_count() == 2 && (*c2).id == 3);
        Compartido<Recurso> c3{new Recurso(4)};
        c3 = c1;                   // libera el Recurso(4)
        assert(vivos == 1 && c1.use_count() == 3);
    }
    assert(vivos == 0);
    std::cout << "memoria: sin fugas, todas las comprobaciones superadas\n";
}
