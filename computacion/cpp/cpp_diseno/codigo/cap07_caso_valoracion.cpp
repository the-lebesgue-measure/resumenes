// Capítulo 7: caso de estudio, una biblioteca de valoración (Joshi, caps. 1--10 y 14).
// Pagos polimórficos con clone, puente con semántica de valor, parámetros constantes,
// recolector de estadísticas (estrategia) y tabla de convergencia (decorador),
// generador aleatorio con adaptador y decorador antitético, motor Monte Carlo,
// fábrica con registro automático, y volatilidad implícita con solucionadores plantilla.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

// ---- Pagos ----
class PayOff {
public:
    virtual ~PayOff() = default;
    virtual double operator()(double spot) const = 0;
    virtual std::unique_ptr<PayOff> clone() const = 0;
};
template <typename D>
class PayOffCRTP : public PayOff {                  // CRTP: clone sin repetir código (Joshi, §14.3)
public:
    std::unique_ptr<PayOff> clone() const override { return std::make_unique<D>(static_cast<const D&>(*this)); }
};
class PayOffCall : public PayOffCRTP<PayOffCall> {
    double k;
public:
    explicit PayOffCall(double k) : k{k} {}
    double operator()(double s) const override { return std::max(s - k, 0.0); }
};
class PayOffPut : public PayOffCRTP<PayOffPut> {
    double k;
public:
    explicit PayOffPut(double k) : k{k} {}
    double operator()(double s) const override { return std::max(k - s, 0.0); }
};
class PayOffDigital : public PayOffCRTP<PayOffDigital> {
    double k;
public:
    explicit PayOffDigital(double k) : k{k} {}
    double operator()(double s) const override { return s > k ? 1.0 : 0.0; }
};

class PayOffBridge {                                // puente: semántica de valor
    std::unique_ptr<PayOff> p;
public:
    PayOffBridge(const PayOff& x) : p{x.clone()} {}
    PayOffBridge(const PayOffBridge& o) : p{o.p->clone()} {}
    PayOffBridge& operator=(PayOffBridge o) noexcept { std::swap(p, o.p); return *this; }
    double operator()(double s) const { return (*p)(s); }
};

// ---- Parámetros: el motor solo pide integrales ----
class Parametro {
public:
    virtual ~Parametro() = default;
    virtual double integral(double t0, double t1) const = 0;
    virtual double integral_cuadrado(double t0, double t1) const = 0;
};
class ParametroConstante : public Parametro {
    double v;
public:
    explicit ParametroConstante(double x) : v{x} {}
    double integral(double t0, double t1) const override { return v * (t1 - t0); }
    double integral_cuadrado(double t0, double t1) const override { return v * v * (t1 - t0); }
};

// ---- Estadísticas: estrategia y decorador ----
class Estadisticas {
public:
    virtual ~Estadisticas() = default;
    virtual void anota(double x) = 0;
    virtual std::vector<std::vector<double>> resultados() const = 0;
};
class Media : public Estadisticas {
    double s = 0;
    long long n = 0;
public:
    void anota(double x) override { s += x; ++n; }
    std::vector<std::vector<double>> resultados() const override { return {{s / static_cast<double>(n)}}; }
};
class TablaConvergencia : public Estadisticas {      // decorador: envuelve otro recolector
    std::unique_ptr<Estadisticas> interno;
    std::vector<std::vector<double>> tabla;
    long long n = 0, siguiente = 2;
public:
    explicit TablaConvergencia(std::unique_ptr<Estadisticas> e) : interno{std::move(e)} {}
    void anota(double x) override {
        interno->anota(x);
        if (++n == siguiente) {
            siguiente *= 2;
            for (auto r : interno->resultados()) { r.push_back(static_cast<double>(n)); tabla.push_back(r); }
        }
    }
    std::vector<std::vector<double>> resultados() const override { return tabla; }
};

// ---- Generadores: base, adaptador y decorador antitético ----
class Aleatorio {
public:
    virtual ~Aleatorio() = default;
    virtual double gaussiana() = 0;
};
class CongruencialPM {                               // generador existente con otra interfaz
    std::uint64_t x;
public:
    explicit CongruencialPM(std::uint64_t s) : x{s} {}
    std::uint64_t siguiente() { return x = (x * 16807) % 2147483647; }
};
class AdaptadorPM : public Aleatorio {
    CongruencialPM g;
    std::normal_distribution<double> n;
    struct Urbg {                                     // adapta a la interfaz URBG de <random>
        CongruencialPM& g;
        using result_type = std::uint64_t;
        static constexpr result_type min() { return 1; }
        static constexpr result_type max() { return 2147483646; }
        result_type operator()() { return g.siguiente(); }
    };
public:
    explicit AdaptadorPM(std::uint64_t s) : g{s} {}
    double gaussiana() override { Urbg u{g}; return n(u); }
};
class Antitetico : public Aleatorio {                // decorador: z, -z, z', -z', ...
    std::unique_ptr<Aleatorio> interno;
    bool impar = false;
    double ultimo = 0;
public:
    explicit Antitetico(std::unique_ptr<Aleatorio> g) : interno{std::move(g)} {}
    double gaussiana() override {
        impar = !impar;
        return impar ? (ultimo = interno->gaussiana()) : -ultimo;
    }
};

// ---- Motor Monte Carlo para opciones europeas bajo Black--Scholes ----
void monte_carlo(const PayOffBridge& pago, double T, double S0, const Parametro& vol, const Parametro& r,
                 long long caminos, Aleatorio& gen, Estadisticas& est) {
    double var = vol.integral_cuadrado(0, T);
    double mov = S0 * std::exp(r.integral(0, T) - 0.5 * var);
    double raiz = std::sqrt(var), desc = std::exp(-r.integral(0, T));
    for (long long i = 0; i < caminos; ++i) est.anota(desc * pago(mov * std::exp(raiz * gen.gaussiana())));
}

// ---- Fórmula cerrada y volatilidad implícita ----
double normal_cdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }
double bs_call(double S, double K, double r, double sigma, double T) {
    double d1 = (std::log(S / K) + (r + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    return S * normal_cdf(d1) - K * std::exp(-r * T) * normal_cdf(d1 - sigma * std::sqrt(T));
}
double bs_vega(double S, double K, double r, double sigma, double T) {
    double d1 = (std::log(S / K) + (r + 0.5 * sigma * sigma) * T) / (sigma * std::sqrt(T));
    return S * std::sqrt(T) * std::exp(-0.5 * d1 * d1) / std::sqrt(2 * 3.14159265358979323846);
}
template <typename F>                                 // bisección genérica (Joshi, §9.3)
double biseccion(double objetivo, double a, double b, double tol, F f) {
    while (b - a > tol) {
        double m = 0.5 * (a + b);
        (f(m) < objetivo ? a : b) = m;
    }
    return 0.5 * (a + b);
}
template <typename F, typename DF>                    // Newton--Raphson genérico (Joshi, §9.4)
double newton(double objetivo, double x, double tol, F f, DF df) {
    for (int i = 0; i < 100; ++i) {
        double dx = (f(x) - objetivo) / df(x);
        x -= dx;
        if (std::abs(dx) < tol) return x;
    }
    throw std::runtime_error("Newton no converge");
}

// ---- Fábrica con registro automático ----
class FabricaPayOff {
    std::map<std::string, std::function<std::unique_ptr<PayOff>(double)>> reg;
    FabricaPayOff() = default;
public:
    static FabricaPayOff& instancia() { static FabricaPayOff f; return f; }
    void registra(const std::string& id, std::function<std::unique_ptr<PayOff>(double)> c) { reg[id] = std::move(c); }
    std::unique_ptr<PayOff> crea(const std::string& id, double k) const {
        auto it = reg.find(id);
        if (it == reg.end()) throw std::invalid_argument("pago desconocido: " + id);
        return it->second(k);
    }
};
template <typename T>
struct Registro {
    explicit Registro(const std::string& id) {
        FabricaPayOff::instancia().registra(id, [](double k) { return std::make_unique<T>(k); });
    }
};
namespace {
Registro<PayOffCall> reg_call{"call"};
Registro<PayOffPut> reg_put{"put"};
Registro<PayOffDigital> reg_digital{"digital"};
}

int main() {
    const double S0 = 100, K = 100, T = 1, sigma = 0.2, r = 0.05;
    ParametroConstante vol(sigma), tipo(r);

    // Valor semántico: copiar el puente clona el pago.
    PayOffBridge b1{PayOffCall(K)};
    PayOffBridge b2 = b1;
    b2 = PayOffBridge{PayOffPut(K)};
    assert(b1(120) == 20 && b2(80) == 20);

    // Monte Carlo con generador adaptado, antitético y tabla de convergencia.
    TablaConvergencia est(std::make_unique<Media>());
    Antitetico gen(std::make_unique<AdaptadorPM>(12345));
    monte_carlo(b1, T, S0, vol, tipo, 1 << 18, gen, est);
    double exacto = bs_call(S0, K, r, sigma, T);
    auto tabla = est.resultados();
    double mc = tabla.back()[0];
    std::cout << "call BS exacta " << exacto << ", Monte Carlo " << mc << " (" << tabla.back()[1] << " caminos)\n";
    assert(std::abs(mc - exacto) < 0.05);
    assert(tabla.size() == 18);                       // una fila por potencia de 2

    // Paridad put--call con la fábrica: C - P = S0 - K e^{-rT}.
    auto put = FabricaPayOff::instancia().crea("put", K);
    Media ep;
    AdaptadorPM g2(999);
    monte_carlo(PayOffBridge{*put}, T, S0, vol, tipo, 1 << 18, g2, ep);
    double paridad = mc - ep.resultados()[0][0] - (S0 - K * std::exp(-r * T));
    assert(std::abs(paridad) < 0.1);
    bool desconocido = false;
    try { (void)FabricaPayOff::instancia().crea("barrera", K); } catch (const std::invalid_argument&) { desconocido = true; }
    assert(desconocido);

    // Volatilidad implícita con dos solucionadores plantilla.
    double precio = bs_call(S0, K, r, 0.3, T);
    auto f = [&](double s) { return bs_call(S0, K, r, s, T); };
    auto df = [&](double s) { return bs_vega(S0, K, r, s, T); };
    double v_bis = biseccion(precio, 0.01, 2.0, 1e-10, f);
    double v_new = newton(precio, 0.2, 1e-12, f, df);
    assert(std::abs(v_bis - 0.3) < 1e-8 && std::abs(v_new - 0.3) < 1e-10);
    std::cout << "volatilidad implícita: bisección " << v_bis << ", Newton " << v_new << "\n";
}
