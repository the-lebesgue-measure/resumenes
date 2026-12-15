// Capítulo 6: organización del código.
// Espacios de nombres (anidados, anónimos, inline para versiones), alias,
// variables inline (ODR), macros frente a constexpr y compilación condicional.
// La compilación separada y los módulos se ilustran en el resumen; aquí todo cabe en un fichero.
#include <cassert>
#include <iostream>
#include <string>

namespace geometria::plano {                 // espacio de nombres anidado (C++17)
struct Punto { double x, y; };
inline double distancia2(Punto a, Punto b) { return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y); }
}  // namespace geometria::plano

namespace biblioteca {
inline namespace v2 {                        // versión por defecto
std::string version() { return "2"; }
}
namespace v1 {
std::string version() { return "1"; }
}
}  // namespace biblioteca

namespace {                                  // enlace interno: invisible desde otras unidades
int auxiliar() { return 42; }
}

inline int global_unica = 7;                 // inline: una sola definición aunque esté en una cabecera

// Macro frente a constexpr: la macro sustituye texto, sin tipos, ámbitos ni precedencia.
#define CUADRADO_MACRO(x) x * x
template <typename T>
constexpr T cuadrado(T x) { return x * x; }

#ifdef NDEBUG
constexpr bool depuracion = false;
#else
constexpr bool depuracion = true;
#endif

#if __cplusplus >= 202302L
constexpr const char* estandar = "C++23 o posterior";
#else
constexpr const char* estandar = "anterior a C++23";
#endif

int main() {
    namespace gp = geometria::plano;         // alias de espacio de nombres
    using gp::Punto;
    assert(gp::distancia2(Punto{0, 0}, Punto{3, 4}) == 25);

    assert(biblioteca::version() == "2" && biblioteca::v1::version() == "1");
    assert(auxiliar() == 42 && global_unica == 7);

    assert(CUADRADO_MACRO(1 + 2) == 5);      // se expande a 1 + 2 * 1 + 2
    assert(cuadrado(1 + 2) == 9);
    int j = 3;
    assert(cuadrado(j++) == 9 && j == 4);    // la función evalúa el argumento una vez

    std::cout << "organización: " << estandar << ", depuración " << (depuracion ? "sí" : "no")
              << ", fichero " << __FILE__ << ":" << __LINE__ << "\n";
}
