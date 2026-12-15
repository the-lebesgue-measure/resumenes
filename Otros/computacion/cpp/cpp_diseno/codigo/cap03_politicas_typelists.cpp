// Capítulo 3: diseño basado en políticas y listas de tipos (Alexandrescu, caps. 1--3).
// Clase anfitriona con políticas de creación y de comprobación, Int2Type, Select,
// detección de convertibilidad y listas de tipos con Length, TypeAt, IndexOf y Append.
#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

// ---- Políticas ----
template <typename T>
struct CreacionNew {
    static T* crea() { return new T; }
    static void destruye(T* p) { delete p; }
};
template <typename T>
struct CreacionPrototipo {                          // política enriquecida: tiene estado
    T* prototipo = nullptr;
    T* crea() { return prototipo ? new T(*prototipo) : nullptr; }
    static void destruye(T* p) { delete p; }
};
struct SinComprobar { template <typename P> static void comprueba(P) {} };
struct ComprobarNulo {
    template <typename P>
    static void comprueba(P p) { if (!p) throw std::logic_error("puntero nulo"); }
};

// Clase anfitriona: combina políticas ortogonales heredando de ellas.
template <typename T, template <class> class Creacion = CreacionNew, typename Comprobacion = SinComprobar>
class Gestor : public Creacion<T>, private Comprobacion {
    T* p = nullptr;
public:
    void nuevo() { p = this->crea(); }
    T& operator*() { Comprobacion::comprueba(p); return *p; }
    ~Gestor() { Creacion<T>::destruye(p); }
};

// ---- Herramientas de tipos ----
template <int v> struct Int2Type { static constexpr int valor = v; };
template <bool c, typename T, typename U> struct Select { using Result = T; };
template <typename T, typename U> struct Select<false, T, U> { using Result = U; };
static_assert(std::is_same_v<Select<(sizeof(int) >= 4), int, long>::Result, int>);

// Conversión detectada mediante sobrecarga y sizeof (técnica de Alexandrescu).
template <typename T, typename U>
class Conversion {
    using Pequeno = char;
    struct Grande { char d[2]; };
    static Pequeno prueba(U);
    static Grande prueba(...);
    static T hace();
public:
    static constexpr bool existe = sizeof(prueba(hace())) == sizeof(Pequeno);
};
struct Base {};
struct Derivada : Base {};
static_assert(Conversion<Derivada*, Base*>::existe && !Conversion<Base*, Derivada*>::existe);
static_assert(Conversion<double, int>::existe && !Conversion<std::string, int>::existe);

// Despacho en compilación con Int2Type: solo se instancia la rama elegida.
template <typename T, bool Polimorfico>
struct Contenedor {
    T* duplica(T* p, Int2Type<true>) { return p->clona(); }
    T* duplica(T* p, Int2Type<false>) { return new T(*p); }
    T* duplica(T* p) { return duplica(p, Int2Type<Polimorfico>{}); }
};
struct Clonable { int v = 3; Clonable* clona() const { return new Clonable{v + 1}; } };

// ---- Listas de tipos ----
struct NullType {};
template <typename H, typename T> struct Typelist { using Head = H; using Tail = T; };
template <typename... Ts> struct MakeTL { using Result = NullType; };
template <typename H, typename... Ts> struct MakeTL<H, Ts...> { using Result = Typelist<H, typename MakeTL<Ts...>::Result>; };

template <typename TL> struct Length;
template <> struct Length<NullType> { static constexpr int value = 0; };
template <typename H, typename T> struct Length<Typelist<H, T>> { static constexpr int value = 1 + Length<T>::value; };

template <typename TL, unsigned i> struct TypeAt;
template <typename H, typename T> struct TypeAt<Typelist<H, T>, 0> { using Result = H; };
template <typename H, typename T, unsigned i> struct TypeAt<Typelist<H, T>, i> { using Result = typename TypeAt<T, i - 1>::Result; };

template <typename TL, typename X> struct IndexOf;
template <typename X> struct IndexOf<NullType, X> { static constexpr int value = -1; };
template <typename X, typename T> struct IndexOf<Typelist<X, T>, X> { static constexpr int value = 0; };
template <typename H, typename T, typename X> struct IndexOf<Typelist<H, T>, X> {
    static constexpr int tmp = IndexOf<T, X>::value;
    static constexpr int value = tmp == -1 ? -1 : 1 + tmp;
};

template <typename TL, typename X> struct Append;
template <typename X> struct Append<NullType, X> { using Result = Typelist<X, NullType>; };
template <typename H, typename T, typename X> struct Append<Typelist<H, T>, X> { using Result = Typelist<H, typename Append<T, X>::Result>; };

using Numericos = MakeTL<char, short, int, long long>::Result;
static_assert(Length<Numericos>::value == 4);
static_assert(std::is_same_v<TypeAt<Numericos, 2>::Result, int>);
static_assert(IndexOf<Numericos, long long>::value == 3 && IndexOf<Numericos, double>::value == -1);
static_assert(Length<Append<Numericos, double>::Result>::value == 5);

// Generación de jerarquías: una "tupla" con un campo por tipo de la lista.
template <typename TL> struct Campos;
template <> struct Campos<NullType> {};
template <typename H, typename T> struct Campos<Typelist<H, T>> : Campos<T> {
    H valor{};
    template <typename X> X& get() {
        if constexpr (std::is_same_v<X, H>) return valor;
        else return Campos<T>::template get<X>();
    }
};

int main() {
    Gestor<int> g;
    g.nuevo();
    *g = 5;
    assert(*g == 5);

    Gestor<std::string, CreacionPrototipo, ComprobarNulo> h;
    bool lanzo = false;
    h.nuevo();                                       // sin prototipo -> nulo
    try { (void)*h; } catch (const std::logic_error&) { lanzo = true; }
    assert(lanzo);
    std::string proto = "plantilla";
    h.prototipo = &proto;
    h.nuevo();                                       // fuga evitada: el anterior era nulo
    assert(*h == "plantilla");

    Clonable c;
    Contenedor<Clonable, true> poli;
    Contenedor<Clonable, false> valor;
    std::unique_ptr<Clonable> a{poli.duplica(&c)}, b{valor.duplica(&c)};
    assert(a->v == 4 && b->v == 3);

    Campos<MakeTL<int, double, std::string>::Result> reg;
    reg.get<int>() = 1;
    reg.get<std::string>() = "x";
    assert(reg.get<int>() == 1 && reg.get<std::string>() == "x" && reg.get<double>() == 0.0);
    std::cout << "políticas y listas de tipos: todas las comprobaciones superadas\n";
}
