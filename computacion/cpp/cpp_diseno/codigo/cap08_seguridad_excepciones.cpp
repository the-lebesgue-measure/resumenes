// Capítulo 8: seguridad frente a excepciones (Joshi, cap. 13).
// Garantías básica y fuerte verificadas con un tipo que lanza al copiar en la n-ésima copia,
// RAII frente a punteros desnudos, regla de casi cero, copiar e intercambiar,
// excepciones en constructores (miembros ya construidos se destruyen) y excepciones de coma flotante.
#include <cassert>
#include <cfenv>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

int vivos = 0;
int copias_hasta_fallo = -1;                    // -1: nunca falla
void quiza_falla() {
    if (copias_hasta_fallo == 0) throw std::runtime_error("fallo al copiar");
    if (copias_hasta_fallo > 0) --copias_hasta_fallo;
}
struct Fragil {
    int v;
    explicit Fragil(int x) : v{x} { ++vivos; }
    Fragil(const Fragil& o) : v{o.v} { quiza_falla(); ++vivos; }
    Fragil& operator=(const Fragil& o) { quiza_falla(); v = o.v; return *this; }
    ~Fragil() { --vivos; }
};

// Garantía básica solamente: si falla a mitad, el destino queda modificado pero válido.
void asigna_basica(std::vector<Fragil>& destino, const std::vector<Fragil>& origen) {
    for (std::size_t i = 0; i < destino.size() && i < origen.size(); ++i) destino[i] = origen[i];
}
// Garantía fuerte: se trabaja sobre una copia y se confirma con un intercambio que no lanza.
void asigna_fuerte(std::vector<Fragil>& destino, const std::vector<Fragil>& origen) {
    std::vector<Fragil> tmp = origen;
    destino.swap(tmp);
}

// Regla de casi cero: ningún miembro especial escrito a mano.
struct Opcion {
    std::string nombre;
    std::shared_ptr<const std::vector<double>> curva;   // compartida entre copias
    std::unique_ptr<double> cache;                        // hace la clase no copiable, solo movible
};
static_assert(!std::is_copy_constructible_v<Opcion> && std::is_nothrow_move_constructible_v<Opcion>);

// Constructor que lanza: los miembros ya construidos se destruyen; el destructor de la clase no se llama.
int destructores_clase = 0;
struct Compuesto {
    Fragil a;
    Fragil b;
    Compuesto(int x, bool falla) : a{x}, b{x} {
        if (falla) throw std::invalid_argument("argumento inválido");
    }
    ~Compuesto() { ++destructores_clase; }
};

int main() {
    // 1. Garantía básica frente a fuerte.
    std::vector<Fragil> d, o;
    for (int i = 0; i < 4; ++i) { d.emplace_back(0); o.emplace_back(i + 1); }
    copias_hasta_fallo = 2;                              // la tercera asignación lanza
    std::vector<int> antes;
    for (auto& x : d) antes.push_back(x.v);
    try { asigna_basica(d, o); } catch (const std::runtime_error&) {}
    copias_hasta_fallo = -1;
    // Estado válido pero cambiado: d[0] y d[1] ya se modificaron, d[2] y d[3] no.
    assert(d[0].v != antes[0] && d[1].v != antes[1] && d[3].v == antes[3]);

    for (auto& x : d) x.v = 0;
    copias_hasta_fallo = 2;                              // la tercera copia lanza
    try { asigna_fuerte(d, o); } catch (const std::runtime_error&) {}
    copias_hasta_fallo = -1;
    for (auto& x : d) assert(x.v == 0);                  // sin cambios: garantía fuerte
    assert(vivos == 8);                                  // sin fugas: la copia parcial se destruyó

    // 2. RAII: la memoria se libera aunque haya una excepción.
    {
        int vivos_antes = vivos;
        try {
            auto p = std::make_unique<Fragil>(1);
            throw std::runtime_error("en medio");
        } catch (const std::runtime_error&) {}
        assert(vivos == vivos_antes);                    // con new/delete desnudos habría una fuga
    }

    // 3. Constructores que lanzan.
    int vivos_antes = vivos;
    try { Compuesto c(1, true); } catch (const std::invalid_argument&) {}
    assert(vivos == vivos_antes && destructores_clase == 0);
    { Compuesto c(1, false); }
    assert(destructores_clase == 1);

    // 4. Regla de casi cero en uso.
    Opcion op{"call", std::make_shared<const std::vector<double>>(std::vector<double>{0.01, 0.02}), nullptr};
    Opcion movida = std::move(op);
    assert(movida.curva->size() == 2 && !op.curva);

    // 5. Coma flotante: no lanza; se comprueban resultados e indicadores.
    std::feclearexcept(FE_ALL_EXCEPT);
    volatile double menos_uno = -1.0;
    double r = std::sqrt(menos_uno);
    assert(std::isnan(r) && std::fetestexcept(FE_INVALID));
    volatile double grande = 1e308;
    double inf = grande * 10;
    assert(!std::isfinite(inf) && std::fetestexcept(FE_OVERFLOW));
    std::cout << "seguridad frente a excepciones: todas las comprobaciones superadas\n";
}
