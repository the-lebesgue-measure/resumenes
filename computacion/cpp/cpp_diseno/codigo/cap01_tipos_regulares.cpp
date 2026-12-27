// Capítulo 1: valores y tipos regulares (Stepanov--McJones, cap. 1--4).
// Concepto de tipo regular, igualdad frente a identidad, procedimientos regulares,
// relaciones de orden débil estricto y selección estable de mínimo y máximo.
#include <algorithm>
#include <cassert>
#include <concepts>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

// Tipo regular: se puede copiar, asignar, comparar por igualdad y construir por defecto,
// y la copia es igual al original.
template <typename T>
concept Regular = std::regular<T>;

struct Racional {
    int n = 0, d = 1;                              // representación no única: 1/2 y 2/4
    friend bool operator==(Racional a, Racional b) { return a.n * b.d == b.n * a.d; }   // igualdad de valor
};
static_assert(Regular<int> && Regular<std::string> && Regular<Racional>);

struct NoRegular { NoRegular(const NoRegular&) = delete; NoRegular() = default; };
static_assert(!Regular<NoRegular>);

// Comprobación de los axiomas de la regularidad para un valor concreto.
template <Regular T>
bool axiomas_regularidad(const T& a) {
    T b = a;                       // copia
    T c;
    c = a;                         // asignación
    return a == a && b == a && c == a && !(b != a);
}

// Procedimiento regular: sustituir argumentos iguales da resultados iguales.
Racional mitad(Racional r) { return {r.n, 2 * r.d}; }

// Orden débil estricto: irreflexivo, transitivo y con equivalencia transitiva.
template <typename T, typename R>
bool es_orden_debil_estricto(const std::vector<T>& xs, R r) {
    auto eq = [&](const T& a, const T& b) { return !r(a, b) && !r(b, a); };
    for (auto& a : xs) {
        if (r(a, a)) return false;
        for (auto& b : xs)
            for (auto& c : xs) {
                if (r(a, b) && r(b, c) && !r(a, c)) return false;
                if (eq(a, b) && eq(b, c) && !eq(a, c)) return false;
            }
    }
    return true;
}

// Selección estable (Stepanov--McJones, cap. 4): ante empate, min devuelve el primero
// y max el segundo, de modo que (min, max) conserva el orden original.
template <typename T, typename R>
const T& select_0_2(const T& a, const T& b, R r) { return r(b, a) ? b : a; }
template <typename T, typename R>
const T& select_1_2(const T& a, const T& b, R r) { return r(b, a) ? a : b; }

int main() {
    assert(axiomas_regularidad(42) && axiomas_regularidad(std::string("x")) && axiomas_regularidad(Racional{1, 2}));
    assert((Racional{1, 2} == Racional{2, 4}));                // mismo valor, distinta representación
    assert((mitad(Racional{1, 2}) == mitad(Racional{2, 4})));  // procedimiento regular

    // Identidad frente a igualdad: dos objetos iguales no son el mismo objeto.
    std::string s1 = "abc", s2 = "abc";
    assert(s1 == s2 && &s1 != &s2);

    using P = std::pair<int, char>;
    std::vector<P> v{{1, 'a'}, {0, 'b'}, {1, 'c'}, {2, 'd'}};
    auto por_clave = [](const P& a, const P& b) { return a.first < b.first; };
    assert(es_orden_debil_estricto(v, por_clave));
    assert(!es_orden_debil_estricto(v, [](const P& a, const P& b) { return a.first <= b.first; }));

    // Empate en la clave: min y max estables.
    const P& mn = select_0_2(v[0], v[2], por_clave);
    const P& mx = select_1_2(v[0], v[2], por_clave);
    assert(mn.second == 'a' && mx.second == 'c');
    // std::max devuelve el PRIMERO ante empate (la crítica de Stepanov); std::minmax sí es estable.
    assert(std::min(v[0], v[2], por_clave).second == 'a' && std::max(v[0], v[2], por_clave).second == 'a');
    auto [mn2, mx2] = std::minmax(v[0], v[2], por_clave);
    assert(mn2.second == 'a' && mx2.second == 'c');
    // stable_sort conserva el orden de los equivalentes.
    std::stable_sort(v.begin(), v.end(), por_clave);
    assert(v[1].second == 'a' && v[2].second == 'c');
    std::cout << "tipos regulares: todas las comprobaciones superadas\n";
}
