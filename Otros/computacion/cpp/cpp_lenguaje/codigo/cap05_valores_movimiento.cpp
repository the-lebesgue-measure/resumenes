// Capítulo 5: valores, constantes y movimiento.
// const/constexpr/consteval, conversiones con nombre, lvalues y rvalues, las cinco
// funciones especiales instrumentadas, elisión de copias y reenvío perfecto.
#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

constexpr int cuadrado(int x) { return x * x; }
consteval int solo_compilacion(int x) { return x + 1; }

struct Contadores { int copias = 0, movimientos = 0; } cnt;

class Buffer {
    std::size_t n = 0;
    double* datos = nullptr;
public:
    Buffer() = default;
    explicit Buffer(std::size_t m) : n{m}, datos{new double[m]{}} {}
    ~Buffer() { delete[] datos; }
    Buffer(const Buffer& o) : n{o.n}, datos{new double[o.n]} {                  // copia profunda
        std::memcpy(datos, o.datos, n * sizeof(double));
        ++cnt.copias;
    }
    Buffer(Buffer&& o) noexcept : n{std::exchange(o.n, 0)}, datos{std::exchange(o.datos, nullptr)} {
        ++cnt.movimientos;                                                       // roba el recurso
    }
    Buffer& operator=(const Buffer& o) { Buffer t{o}; swap(t); return *this; }   // copiar e intercambiar
    Buffer& operator=(Buffer&& o) noexcept { Buffer t{std::move(o)}; swap(t); return *this; }
    void swap(Buffer& o) noexcept { std::swap(n, o.n); std::swap(datos, o.datos); }
    std::size_t size() const { return n; }
    double& operator[](std::size_t i) { return datos[i]; }
};

Buffer fabrica(std::size_t n) { return Buffer(n); }      // elisión garantizada (prvalue)

// Reenvío perfecto: conserva la categoría de valor del argumento.
template <typename T, typename... Args>
T construye(Args&&... args) { return T(std::forward<Args>(args)...); }

std::string categoria(const std::string&) { return "lvalue"; }
std::string categoria(std::string&&) { return "rvalue"; }
template <typename T>
std::string reenvia(T&& x) { return categoria(std::forward<T>(x)); }

int main() {
    static_assert(cuadrado(12) == 144);
    constexpr int k = solo_compilacion(41);
    static_assert(k == 42);

    // Conversiones con nombre.
    double d = 3.9;
    int i = static_cast<int>(d);
    assert(i == 3);
    const int c = 7;
    const int* pc = &c;
    (void)const_cast<int*>(pc);      // quitar const es legal; modificar c no lo sería
    struct B { virtual ~B() = default; };
    struct D : B {};
    D obj;
    B* pb = &obj;
    assert(dynamic_cast<D*>(pb) != nullptr);
    float f = 1.0f;
    assert(std::bit_cast<std::uint32_t>(f) == 0x3F800000u);

    // Categorías de valor.
    std::string s = "hola";
    assert(reenvia(s) == "lvalue" && reenvia(std::string("x")) == "rvalue" && reenvia(std::move(s)) == "rvalue");
    static_assert(std::is_lvalue_reference_v<decltype((s))>);

    // Funciones especiales.
    Buffer a(1000);
    a[0] = 1.5;
    Buffer b = a;                   // copia
    assert(cnt.copias == 1 && b[0] == 1.5);
    Buffer m = std::move(a);        // movimiento: a queda vacío pero válido
    assert(cnt.movimientos == 1 && a.size() == 0 && m.size() == 1000);
    Buffer e = fabrica(10);         // elisión: ni copia ni movimiento
    assert(cnt.copias == 1 && cnt.movimientos == 1 && e.size() == 10);

    // vector mueve los elementos al crecer porque el constructor de movimiento es noexcept.
    static_assert(std::is_nothrow_move_constructible_v<Buffer>);
    std::vector<Buffer> v;
    v.emplace_back(5);
    int copias_antes = cnt.copias;
    for (int t = 0; t < 100; ++t) v.emplace_back(5);
    assert(cnt.copias == copias_antes);

    auto t = construye<std::vector<int>>(3, 7);
    assert(t.size() == 3 && t[2] == 7);
    std::cout << "valores y movimiento: copias=" << cnt.copias << " movimientos=" << cnt.movimientos << "\n";
}
