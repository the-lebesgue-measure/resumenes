// Capítulo 9: disciplinas de cola y calidad de servicio.
// GPS y WFQ con su cota, déficit por turnos, WFQ jerárquico, cubo de fichas y
// GCRA, cota de Parekh y Gallager, búfer de reproducción, RSVP, servicios
// diferenciados y reparto con préstamo.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <deque>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <random>
#include <string>
#include <vector>

using Vec = std::vector<double>;
constexpr double infinito = std::numeric_limits<double>::infinity();

bool cerca(double a, double b, double tol = 1e-6) { return std::abs(a - b) <= tol; }

// ---------- GPS y WFQ ----------

struct Paquete {
    std::size_t clase;
    double talla;
    double llegada;
    double f_virtual = 0;  // fin en el reloj virtual
    double fin_gps = 0;    // fin real en el modelo fluido
    double inicio = 0;     // servicio real, paquete a paquete
    double fin = 0;
};

// Reloj virtual muestreado en instantes dados (para comprobar ejemplos).
using Muestras = std::map<double, double>;

// Modelo fluido: calcula f_virtual y fin_gps. Paquetes ordenados por llegada.
void sirve_gps(std::vector<Paquete>& p, const Vec& peso, double r, Muestras* muestras = nullptr) {
    std::vector<std::deque<std::size_t>> cola(peso.size());
    Vec resto(p.size()), ultimo_f(peso.size(), 0.0);
    double t = 0, v = 0;
    std::size_t sig = 0, hechos = 0;
    while (hechos < p.size()) {
        double suma = 0;
        for (std::size_t c = 0; c < peso.size(); ++c)
            if (!cola[c].empty()) suma += peso[c];
        double prox = sig < p.size() ? p[sig].llegada : infinito;
        std::size_t acaba = peso.size();
        for (std::size_t c = 0; c < peso.size(); ++c) {
            if (cola[c].empty()) continue;
            const double fin = t + resto[cola[c].front()] / (r * peso[c] / suma);
            if (fin <= prox) {
                prox = fin;
                acaba = c;
            }
        }
        if (muestras != nullptr)
            for (auto& [instante, valor] : *muestras)
                if (instante >= t && instante <= prox) valor = v + (suma > 0 ? (instante - t) / suma : 0);
        const double dt = prox - t;
        for (std::size_t c = 0; c < peso.size(); ++c)
            if (!cola[c].empty()) resto[cola[c].front()] -= dt * r * peso[c] / suma;
        if (suma > 0) v += dt / suma;
        t = prox;
        if (acaba < peso.size()) {
            p[cola[acaba].front()].fin_gps = t;
            cola[acaba].pop_front();
            ++hechos;
        } else {
            Paquete& q = p[sig];
            q.f_virtual = std::max(v, ultimo_f[q.clase]) + q.talla / (r * peso[q.clase]);
            ultimo_f[q.clase] = q.f_virtual;
            resto[sig] = q.talla;
            cola[q.clase].push_back(sig++);
        }
    }
}

// Servicio real sin interrupción: el menor f_virtual entre los que han llegado.
std::vector<std::size_t> sirve_wfq(std::vector<Paquete>& p, double r) {
    std::vector<std::size_t> orden;
    std::vector<bool> hecho(p.size(), false);
    double t = 0;
    std::size_t primero = 0;
    while (orden.size() < p.size()) {
        std::size_t mejor = p.size();
        for (std::size_t i = primero; i < p.size() && p[i].llegada <= t + 1e-9; ++i)
            if (!hecho[i] && (mejor == p.size() || p[i].f_virtual < p[mejor].f_virtual - 1e-9)) mejor = i;
        if (mejor == p.size()) {
            t = p[primero].llegada;
            continue;
        }
        p[mejor].inicio = t;
        t += p[mejor].talla / r;
        p[mejor].fin = t;
        hecho[mejor] = true;
        orden.push_back(mejor);
        while (primero < p.size() && hecho[primero]) ++primero;
    }
    return orden;
}

void prueba_ejemplos_wfq() {
    {  // Tamaños 1001 y 400, clases siempre activas.
        std::vector<Paquete> p;
        for (int i = 0; i < 6; ++i) p.push_back({0, 1001, 0});
        for (int i = 0; i < 15; ++i) p.push_back({1, 400, 0});
        sirve_gps(p, {0.5, 0.5}, 1);
        const auto orden = sirve_wfq(p, 1);
        const std::vector<std::size_t> esperado{6, 7, 0, 8, 9, 10, 1};
        assert(std::equal(esperado.begin(), esperado.end(), orden.begin()));
        const Vec fines{400, 800, 1801, 2201, 2601, 3001, 4002};
        for (std::size_t i = 0; i < 7; ++i) assert(cerca(p[orden[i]].fin, fines[i]));
        assert(cerca(p[0].f_virtual, 2002) && cerca(p[10].f_virtual, 4000));
    }
    {  // Ronda bit a bit con tres clases. Con pesos 1/3, V = 3R.
        std::vector<Paquete> p{{0, 1000, 0},   {0, 1000, 0},   {1, 600, 800}, {1, 400, 800},
                               {1, 400, 800},  {2, 200, 1200}, {2, 200, 2100}};
        Muestras m{{1000, 0}, {1600, 0}, {1800, 0}, {2200, 0}, {2400, 0}, {3400, 0}, {3800, 0}};
        const double tercio = 1.0 / 3;
        sirve_gps(p, {tercio, tercio, tercio}, 1, &m);
        const Vec f{1000, 2000, 1400, 1800, 2200, 1200, 1550};
        for (std::size_t i = 0; i < p.size(); ++i) assert(cerca(p[i].f_virtual / 3, f[i]));
        const auto orden = sirve_wfq(p, 1);
        assert((orden == std::vector<std::size_t>{0, 2, 5, 3, 6, 1, 4}));
        const Vec inicio{0, 1000, 1600, 1800, 2200, 2400, 3400};
        for (std::size_t i = 0; i < orden.size(); ++i) assert(cerca(p[orden[i]].inicio, inicio[i]));
        assert(cerca(m[1000] / 3, 900) && cerca(m[1600] / 3, 1133.33, 0.01) && cerca(m[1800] / 3, 1200));
        assert(cerca(m[2200] / 3, 1383.33, 0.01) && cerca(m[2400] / 3, 1450));
        // Al final, R debe valer el mayor fin virtual: 2200. El libro da 1950 y 2350.
        assert(cerca(m[3400] / 3, 1900) && cerca(m[3800] / 3, 2200));
    }
    {  // P2 se adelanta a Q2 y a R1.
        std::vector<Paquete> p{{0, 1, 0}, {1, 2, 0}, {0, 10, 2}, {1, 6, 4}, {2, 5, 10}};
        const double tercio = 1.0 / 3;
        sirve_gps(p, {tercio, tercio, tercio}, 1);
        assert(cerca(p[3].f_virtual, 24) && cerca(p[4].f_virtual, 30));
        assert((sirve_wfq(p, 1) == std::vector<std::size_t>{0, 1, 2, 3, 4}));
        assert(p[3].fin_gps < p[4].fin_gps && p[4].fin_gps < p[2].fin_gps);
    }
    {  // Q2 y P1 se adelantan a R1.
        std::vector<Paquete> p{{0, 1000, 0}, {1, 200, 0}, {1, 300, 0}, {2, 100, 600}};
        const double tercio = 1.0 / 3;
        sirve_gps(p, {tercio, tercio, tercio}, 1);
        assert((sirve_wfq(p, 1) == std::vector<std::size_t>{1, 2, 0, 3}));
        assert(p[1].fin_gps < p[3].fin_gps && p[3].fin_gps < p[2].fin_gps && p[2].fin_gps < p[0].fin_gps);
    }
}

void prueba_cota_wfq() {
    std::mt19937 gen{2026};
    double peor = 0;
    long adelantos = 0, total = 0;
    for (int caso = 0; caso < 2000; ++caso) {
        const std::size_t clases = 2 + gen() % 4;
        Vec peso(clases);
        for (double& w : peso) w = 1 + static_cast<double>(gen() % 9);
        const double s = std::accumulate(peso.begin(), peso.end(), 0.0);
        for (double& w : peso) w /= s;
        std::vector<Paquete> p;
        double t = 0, lmax = 0;
        for (int i = 0; i < 60; ++i) {
            t += static_cast<double>(gen() % 700);
            p.push_back({gen() % clases, 40 + static_cast<double>(gen() % 1460), t});
            lmax = std::max(lmax, p.back().talla);
        }
        sirve_gps(p, peso, 2.0);
        sirve_wfq(p, 2.0);
        for (const Paquete& q : p) {
            const double retraso = (q.fin - q.fin_gps) / (lmax / 2.0);
            assert(retraso <= 1 + 1e-6);
            peor = std::max(peor, retraso);
            adelantos += q.fin < q.fin_gps ? 1 : 0;
            ++total;
        }
    }
    std::cout << "WFQ frente a GPS: peor retraso, " << peor << " de la cota; "
              << 100 * adelantos / total << " % de los paquetes acaban antes que en GPS\n";
    assert(peor > 0.9);
}

// Reparto entre un flujo cortés (llega a 0,3) y uno codicioso (a 5), enlace 1.
void prueba_aislamiento() {
    std::mt19937 gen{2026};
    const int huecos = 100'000;
    int fifo_a = 0, fifo_total = 0, fq_a = 0;
    std::deque<int> fifo;
    int cola_a = 0, cola_b = 0, turno = 0;
    for (int t = 0; t < huecos; ++t) {
        std::vector<int> llegan(5, 1);
        if (gen() % 10 < 3) llegan.insert(llegan.begin() + static_cast<long>(gen() % 6), 0);
        for (int f : llegan) {
            if (fifo.size() < 100) fifo.push_back(f);
            int& c = f == 0 ? cola_a : cola_b;
            if (c < 50) ++c;
        }
        fifo_a += fifo.front() == 0 ? 1 : 0;
        ++fifo_total;
        fifo.pop_front();
        const bool sirve_a = cola_a > 0 && (turno == 0 || cola_b == 0);
        fq_a += sirve_a ? 1 : 0;
        --(sirve_a ? cola_a : cola_b);
        turno = sirve_a ? 1 : 0;
    }
    const double a = static_cast<double>(fifo_a) / fifo_total, b = static_cast<double>(fq_a) / huecos;
    std::cout << "Flujo que pide 0.3 frente a uno que inunda: FIFO le da " << a << ", cola justa " << b << '\n';
    assert(a < 0.1 && cerca(b, 0.3, 0.01));
}

// ---------- Déficit por turnos ----------

class Drr {
public:
    explicit Drr(Vec cuantos) : cuanto_(std::move(cuantos)), deficit_(cuanto_.size(), 0.0), cola_(cuanto_.size()) {}
    void mete(std::size_t c, double talla) { cola_[c].push_back(talla); }
    double deficit(std::size_t c) const { return deficit_[c]; }
    std::vector<double> turno(std::size_t c) {  // paquetes enviados en su turno
        std::vector<double> sale;
        if (cola_[c].empty()) return sale;
        deficit_[c] += cuanto_[c];
        while (!cola_[c].empty() && cola_[c].front() <= deficit_[c]) {
            deficit_[c] -= cola_[c].front();
            sale.push_back(cola_[c].front());
            cola_[c].pop_front();
        }
        if (cola_[c].empty()) deficit_[c] = 0;
        return sale;
    }

private:
    Vec cuanto_, deficit_;
    std::vector<std::deque<double>> cola_;
};

void prueba_drr() {
    Drr d({1000});
    for (int i = 0; i < 50; ++i) d.mete(0, 600);
    const std::vector<std::size_t> enviados{1, 2, 2};
    const Vec deficit{400, 200, 0};
    for (std::size_t i = 0; i < 3; ++i) {
        assert(d.turno(0).size() == enviados[i]);
        assert(cerca(d.deficit(0), deficit[i]));
    }
    Drr corto({1000});  // al vaciarse, no guarda crédito
    corto.mete(0, 400);
    corto.mete(0, 400);
    assert(corto.turno(0).size() == 2 && corto.deficit(0) == 0);

    std::mt19937 gen{2026};  // pesos 40 y 60, tamaños muy distintos
    Drr w({400, 600});
    for (int i = 0; i < 200'000; ++i) {
        w.mete(0, 1500);
        w.mete(1, 40 + static_cast<double>(gen() % 200));
    }
    Vec bytes(2, 0.0);
    for (int ronda = 0; ronda < 20'000; ++ronda)
        for (std::size_t c = 0; c < 2; ++c)
            for (double x : w.turno(c)) bytes[c] += x;
    assert(cerca(bytes[0] / (bytes[0] + bytes[1]), 0.4, 0.001));
}

// ---------- WFQ jerárquico ----------

class Nodo {
public:
    Nodo(std::string nombre, double alfa) : nombre_(std::move(nombre)), alfa_(alfa) {}
    Nodo* hijo(const std::string& nombre, double alfa) {
        hijos_.push_back(std::make_unique<Nodo>(nombre, alfa));
        hijos_.back()->padre_ = this;
        return hijos_.back().get();
    }
    void mete(double talla) {  // solo en hojas; avisa hacia la raíz
        cola_.push_back(talla);
        if (cola_.size() == 1) activa();
    }
    bool activo() const {
        if (hijos_.empty()) return !cola_.empty();
        return std::any_of(hijos_.begin(), hijos_.end(), [](const auto& h) { return h->activo(); });
    }
    std::string saca() { return saca_hoja()->nombre_; }

private:
    std::string nombre_;
    double alfa_;
    Nodo* padre_ = nullptr;
    std::vector<std::unique_ptr<Nodo>> hijos_;
    std::deque<double> cola_;
    double reloj_ = 0;       // reloj virtual del nodo; solo corre al transmitir
    double inicio_sig_ = 0;  // NextStart, en el reloj del padre

    void activa() {
        if (padre_ == nullptr) return;
        const auto activos = std::count_if(padre_->hijos_.begin(), padre_->hijos_.end(),
                                           [](const auto& h) { return h->activo(); });
        inicio_sig_ = padre_->reloj_;
        if (activos == 1) padre_->activa();
    }
    Nodo* elige() const {
        Nodo* mejor = nullptr;
        double menor = infinito;
        for (const auto& h : hijos_) {
            if (!h->activo()) continue;
            const double f = h->inicio_sig_ + h->mira() / h->alfa_;
            if (f < menor - 1e-9) {
                menor = f;
                mejor = h.get();
            }
        }
        return mejor;
    }
    double mira() const { return hijos_.empty() ? cola_.front() : elige()->mira(); }
    Nodo* saca_hoja() {
        if (hijos_.empty()) {
            cola_.pop_front();
            return this;
        }
        Nodo* h = elige();
        const double talla = h->mira();
        double suma = 0;
        for (const auto& x : hijos_)
            if (x->activo()) suma += x->alfa_;
        h->inicio_sig_ += talla / h->alfa_;
        Nodo* hoja = h->saca_hoja();
        reloj_ += talla / suma;
        return hoja;
    }
};

void prueba_jerarquia() {
    {  // Raíz: C (80 %, con A 15/16 y B 1/16) y D (20 %).
        Nodo raiz("raiz", 1);
        Nodo* c = raiz.hijo("C", 0.8);
        Nodo* d = raiz.hijo("D", 0.2);
        Nodo* a = c->hijo("a", 15.0 / 16);
        Nodo* b = c->hijo("b", 1.0 / 16);
        for (int i = 0; i < 1000; ++i) {
            b->mete(1);
            d->mete(1);
        }
        std::string s;
        for (int i = 0; i < 10; ++i) s += raiz.saca();
        assert(s == "bbbbDbbbbD");
        for (int i = 0; i < 1000; ++i) a->mete(1);
        std::map<std::string, int> n;
        for (int i = 0; i < 20; ++i) ++n[raiz.saca()];
        assert(n["a"] == 15 && n["b"] == 1 && n["D"] == 4);  // B pasa del 80 % al 5 %
    }
    {  // Dos equipos al 50 %; D calla y C recibe la parte entera del suyo.
        Nodo raiz("raiz", 1);
        Nodo* izq = raiz.hijo("izq", 0.5);
        Nodo* der = raiz.hijo("der", 0.5);
        Nodo* a = izq->hijo("A", 0.5);
        Nodo* b = izq->hijo("B", 0.5);
        Nodo* c = der->hijo("C", 0.5);
        der->hijo("D", 0.5);
        for (int i = 0; i < 1000; ++i) {
            a->mete(1);
            b->mete(1);
            c->mete(1);
        }
        std::map<std::string, int> n;
        for (int i = 0; i < 400; ++i) ++n[raiz.saca()];
        assert(n["A"] == 100 && n["B"] == 100 && n["C"] == 200);
    }
}

// Reparto con préstamo (HTB): cada nodo reparte entre sus hijos activos en
// proporción a su tasa garantizada.
struct Rama {
    std::string nombre;
    double tasa;
    bool activa = true;
    std::vector<Rama> hijas{};
};
bool tiene_trafico(const Rama& r) {
    if (r.hijas.empty()) return r.activa;
    return std::any_of(r.hijas.begin(), r.hijas.end(), tiene_trafico);
}
void reparte(const Rama& r, double total, std::map<std::string, double>& salida) {
    if (r.hijas.empty()) {
        salida[r.nombre] = total;
        return;
    }
    double suma = 0;
    for (const Rama& h : r.hijas)
        if (tiene_trafico(h)) suma += h.tasa;
    for (const Rama& h : r.hijas)
        if (tiene_trafico(h)) reparte(h, total * h.tasa / suma, salida);
}

void prueba_prestamo() {
    Rama raiz{"R", 600, true, {{"N", 200, true, {{"L1", 40}, {"L2", 40}, {"L3", 80}}}, {"M", 100}}};
    std::map<std::string, double> x;
    reparte(raiz.hijas[0], 200, x);  // solo piden a N
    assert(cerca(x["L1"], 50) && cerca(x["L3"], 100));
    x.clear();
    reparte(raiz, 600, x);  // piden también a la raíz
    assert(cerca(x["L1"], 100) && cerca(x["L3"], 200) && cerca(x["M"], 200));
    raiz.hijas[1].activa = false;
    x.clear();
    reparte(raiz, 600, x);
    assert(cerca(x["L1"], 150) && cerca(x["L2"], 150) && cerca(x["L3"], 300));
}

// ---------- Cubo de fichas ----------

class Cubo {
public:
    Cubo(double tasa, double fondo) : tasa_(tasa), fondo_(fondo), nivel_(fondo) {}
    Cubo(double tasa, double fondo, double inicial) : tasa_(tasa), fondo_(fondo), nivel_(inicial) {}
    double nivel(double t) {
        nivel_ = std::min(fondo_, nivel_ + tasa_ * (t - antes_));
        antes_ = t;
        return nivel_;
    }
    bool cumple(double t, double talla = 1) { return nivel(t) >= talla - 1e-9; }
    void gasta(double talla = 1) { nivel_ -= talla; }
    bool pasa(double t, double talla = 1) {
        if (!cumple(t, talla)) return false;
        gasta(talla);
        return true;
    }
    double espera(double t, double talla = 1) { return std::max(0.0, (talla - nivel(t)) / tasa_); }

private:
    double tasa_, fondo_, nivel_, antes_ = 0;
};

class Gcra {
public:
    Gcra(double t, double tau) : t_(t), tau_(tau) {}
    bool pasa(double ahora) {
        if (ahora < tat_ - tau_ - 1e-9) return false;
        tat_ = std::max(ahora, tat_) + t_;
        return true;
    }

private:
    double t_, tau_, tat_ = 0;
};

void prueba_cubo() {
    auto conformes = [](const Vec& llegadas) {
        Cubo c(1.0 / 3, 4);
        return std::count_if(llegadas.begin(), llegadas.end(), [&](double t) { return c.pasa(t); });
    };
    assert(conformes({0, 0, 0, 2, 3, 6, 9, 12}) == 8);
    assert(conformes({0, 0, 0, 0, 12, 12, 12, 12, 24, 24, 24, 24}) == 12);
    assert(conformes({0, 0, 0, 0, 3, 6, 12, 12}) == 8);
    assert(conformes({0, 1, 2, 3, 4, 5}) == 5);  // el de T = 5 no cumple

    // Dos cubos: secuencia más rápida.
    Cubo pico(1, 1.5), medio(0.2, 6);
    const Vec esperado{0, 0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 10, 15, 20};
    double t = 0;
    for (double e : esperado) {
        t += std::max(pico.espera(t), medio.espera(t));
        assert(cerca(t, e));
        pico.nivel(t);
        medio.nivel(t);
        pico.gasta();
        medio.gasta();
    }

    // GCRA(T, tau) equivale a TB(1/T, 1 + tau/T).
    std::mt19937 gen{2026};
    long distintas = 0;
    for (int caso = 0; caso < 500; ++caso) {
        const double periodo = 1 + static_cast<double>(gen() % 8), tau = static_cast<double>(gen() % 30) / 4;
        Gcra g(periodo, tau);
        Cubo c(1 / periodo, 1 + tau / periodo), libro(1 / periodo, (tau + 1) / periodo);
        double ahora = 0;
        for (int i = 0; i < 200; ++i) {
            ahora += static_cast<double>(gen() % 9) / 4 * periodo / 2;
            const bool ok = g.pasa(ahora);
            assert(ok == c.pasa(ahora));
            distintas += ok != libro.pasa(ahora) ? 1 : 0;
        }
    }
    assert(distintas > 0);  // (tau+1)/T solo vale si T = 1

    // PD: A envía 1 MB/s constante; B, 0,5 dos segundos y 2 uno. Bytes a pasos
    // de 1 ms y cubo vacío al empezar: B necesita 1 MB de fondo.
    auto cabe = [](double fondo) {
        Cubo c(1.0, fondo, 0.0);
        for (int ms = 1; ms <= 30'000; ++ms) {
            const int fase = ((ms - 1) / 1000) % 3;
            if (!c.pasa(ms / 1000.0, (fase == 2 ? 2.0 : 0.5) / 1000)) return false;
        }
        return true;
    };
    assert(cabe(1.001) && !cabe(0.99));  // 1 MB, más la talla de un paso
}

void prueba_cola_del_cubo() {
    // Tráfico conforme a TB(r,B) por varios encaminadores de tasa >= r: la cola
    // total no pasa de B y el retardo de cola total no pasa de B/r (fluido).
    std::mt19937 gen{2026};
    double peor = 0;
    for (int caso = 0; caso < 200; ++caso) {
        const double r = 1, b = 20;
        Cubo c(r, b);
        std::vector<double> cola(4, 0.0);
        std::vector<double> tasa(4);
        for (double& x : tasa) x = gen() % 2 == 0 ? 1.0 : 1.0 + static_cast<double>(gen() % 100) / 100;
        double enviado = 0;
        const double dt = 0.5;
        for (int i = 0; i < 2000; ++i) {
            const double t = i * dt;
            const double nivel = c.nivel(t);
            const double q = gen() % 10 == 0 ? nivel : std::min(nivel, static_cast<double>(gen() % 3) * 0.3);
            c.gasta(q);
            enviado += q;
            assert(enviado <= r * t + b + 1e-6);  // línea roja
            double pasa = q;
            for (std::size_t k = 0; k < cola.size(); ++k) {
                cola[k] += pasa;
                peor = std::max(peor, std::accumulate(cola.begin(), cola.end(), 0.0));
                pasa = std::min(cola[k], tasa[k] * dt);
                cola[k] -= pasa;
            }
        }
        assert(peor <= b + 1e-6);
    }
    assert(peor > 0.95 * 20);
    // Ancho de banda para un retardo máximo D: max(r, B/D).
    assert(cerca(std::max(1.0 / 3, 10.0 / 40), 1.0 / 3) && cerca(std::max(1.0 / 3, 10.0 / 20), 0.5));
}

// ---------- Cota de Parekh y Gallager ----------

struct Resultado {
    double peor, cota;
};
// Un flujo TB(r,B), con paquetes de talla S, atraviesa n encaminadores WFQ de
// tasa 1 con otras tres clases que envían sin parar.
Resultado atraviesa(double r, double b, double s, double peso, int n, std::mt19937& gen, int cuantos) {
    Vec llegada;
    Cubo c(r, b);
    double t = 0;
    for (int i = 0; i < cuantos; ++i) {
        if (gen() % 40 == 0) t += static_cast<double>(gen() % 100) * s;  // pausas: se llena el cubo
        t += c.espera(t, s);
        assert(c.pasa(t, s));
        llegada.push_back(t);
    }
    const Vec salida0 = llegada;
    const double smax = 1500;
    double cota = b / peso;
    for (int k = 0; k < n; ++k) {
        std::vector<Paquete> p;
        for (double x : llegada) p.push_back({0, s, x});
        const double fin = llegada.back() + 20'000;
        for (std::size_t clase = 1; clase <= 3; ++clase) {
            double x = 0, trabajo = 0;
            while (trabajo < fin) {
                const double talla = 40 + static_cast<double>(gen() % 1461);
                p.push_back({clase, talla, x});
                x += talla * static_cast<double>(gen() % 3);
                trabajo += talla;
            }
        }
        std::stable_sort(p.begin(), p.end(), [](const Paquete& u, const Paquete& v) { return u.llegada < v.llegada; });
        const double otra = (1 - peso) / 3;
        sirve_gps(p, {peso, otra, otra, otra}, 1);
        sirve_wfq(p, 1);
        llegada.clear();
        for (const Paquete& q : p)
            if (q.clase == 0) llegada.push_back(q.fin);
        cota += s / peso + smax;
    }
    double peor = 0;
    for (std::size_t i = 0; i < llegada.size(); ++i) peor = std::max(peor, llegada[i] - salida0[i]);
    return {peor, cota};
}

void prueba_parekh_gallager() {
    std::mt19937 gen{2026};
    double razon = 0;
    for (int caso = 0; caso < 20; ++caso) {
        const double peso = 0.1 + 0.1 * static_cast<double>(gen() % 4);
        const Resultado x = atraviesa(peso, 200.0 * static_cast<double>(1 + gen() % 10), 200, peso,
                                      1 + static_cast<int>(gen() % 4), gen, 200);
        assert(x.peor <= x.cota + 1e-6);
        razon = std::max(razon, x.peor / x.cota);
    }
    std::cout << "Parekh y Gallager: el peor retardo simulado es " << razon << " de la cota\n";
    // Si la tasa garantizada es menor que r, el retardo crece sin límite.
    const Resultado corto = atraviesa(0.4, 1000, 200, 0.2, 1, gen, 200);
    const Resultado largo = atraviesa(0.4, 1000, 200, 0.2, 1, gen, 800);
    assert(corto.peor > corto.cota && largo.peor > 3 * corto.peor);
}

// ---------- Búfer de reproducción ----------

void prueba_reproduccion() {
    const Vec enviado{0, 20, 40, 60, 80}, recibido{50, 65, 120, 125, 130};
    auto perdidos = [&](double bufer) {
        int n = 0;
        for (std::size_t i = 0; i < enviado.size(); ++i) n += recibido[i] > enviado[i] + 50 + bufer ? 1 : 0;
        return n;
    };
    assert(perdidos(0) == 2 && perdidos(25) == 1 && perdidos(30) == 0);

    // Punto de reproducción frente a pérdidas, con retardo mínimo de 50 ms y
    // variación exponencial de media 15.
    std::mt19937 gen{2026};
    std::exponential_distribution<double> extra(1.0 / 15);
    Vec retardos(200'000);
    for (double& x : retardos) x = 50 + extra(gen);
    std::cout << "Paquetes tarde segun el punto de reproduccion:";
    for (double punto : {80.0, 100.0, 150.0}) {
        const auto tarde = std::count_if(retardos.begin(), retardos.end(), [&](double x) { return x > punto; });
        const double f = static_cast<double>(tarde) / static_cast<double>(retardos.size());
        assert(cerca(f, std::exp(-(punto - 50) / 15), 0.003));
        std::cout << "  " << punto << " ms: " << 100 * f << " %";
    }
    std::cout << '\n';
}

// ---------- RSVP ----------

class Rsvp {
public:
    static constexpr double caducidad = 90;
    // PATH: cada nodo participante apunta el anterior participante y firma.
    void path(const std::vector<std::string>& ruta, const std::map<std::string, bool>& participa) {
        std::string anterior = ruta.front();
        for (std::size_t i = 1; i < ruta.size(); ++i) {
            if (!participa.at(ruta[i])) continue;
            hacia_atras_[ruta[i]] = anterior;
            anterior = ruta[i];
        }
    }
    // RESV: sube por el camino inverso; se detiene si ya hay reserva suficiente.
    // Devuelve los nodos donde ha pedido algo nuevo, o nada si alguno la niega.
    std::optional<std::vector<std::string>> resv(const std::string& receptor, const std::string& emisor,
                                                 double tasa, double ahora) {
        std::vector<std::string> pide;
        for (std::string n = hacia_atras_.at(receptor); n != emisor; n = hacia_atras_.at(n)) {
            Reserva& r = reservas_[n];
            const bool vigente = ahora - r.fecha <= caducidad;
            if (vigente && r.tasa >= tasa) {
                r.fecha = ahora;
                break;  // se fusiona
            }
            if (tasa > capacidad_) return std::nullopt;
            r = {tasa, ahora};
            pide.push_back(n);
        }
        return pide;
    }
    double reservado(const std::string& n, double ahora) const {
        const auto it = reservas_.find(n);
        return it != reservas_.end() && ahora - it->second.fecha <= caducidad ? it->second.tasa : 0;
    }

private:
    struct Reserva {
        double tasa = 0, fecha = -1e9;
    };
    double capacidad_ = 10;
    std::map<std::string, std::string> hacia_atras_;
    std::map<std::string, Reserva> reservas_;
};

void prueba_rsvp() {
    using Lista = std::vector<std::string>;
    const std::map<std::string, bool> todos{{"R1", true}, {"R2", true}, {"R3", true}, {"R2a", false},
                                            {"R2b", false}, {"R5", true}, {"B", true}, {"C", true}};
    Rsvp red;
    red.path({"A", "R1", "R2", "R3", "B"}, todos);
    assert((red.resv("B", "A", 2, 0) == Lista{"R3", "R2", "R1"}));  // camino inverso exacto
    red.path({"A", "R1", "R2", "R5", "C"}, todos);
    assert((red.resv("C", "A", 1, 10) == Lista{"R5"}));              // se fusiona en R2
    assert((red.resv("C", "A", 3, 20) == Lista{"R5", "R2", "R1"}));  // pide más: sube
    assert(!red.resv("B", "A", 50, 30).has_value());                 // no admitida
    assert(red.reservado("R3", 60) == 2 && red.reservado("R3", 200) == 0);  // caduca
    Rsvp nube;  // R2a y R2b no participan
    nube.path({"A", "R1", "R2a", "R2b", "R3", "B"}, todos);
    assert((nube.resv("B", "A", 1, 0) == Lista{"R3", "R1"}));
    assert(static_cast<int>(2.5e9 / 64e3) == 39'062);  // flujos de voz en 2,5 Gbps
}

// ---------- Servicios diferenciados ----------

enum class Descarte { bajo = 0b010, medio = 0b100, alto = 0b110 };

int dscp_af(int clase, Descarte d) { return clase << 3 | static_cast<int>(d); }

// Marcador de borde con dos cubos: comprometido y excedente.
class Marcador {
public:
    Marcador(double tasa, double comprometido, double exceso) : c_(tasa, comprometido), e_(tasa, exceso) {}
    Descarte marca(double t, double talla) {
        const bool c = c_.cumple(t, talla), e = e_.cumple(t, talla);
        if (e) e_.gasta(talla);
        if (c) {
            c_.gasta(talla);
            return Descarte::bajo;
        }
        return e ? Descarte::medio : Descarte::alto;
    }

private:
    Cubo c_, e_;
};

double rio(double media, double min, double max, double maxp) {
    if (media <= min) return 0;
    return media >= max ? 1 : maxp * (media - min) / (max - min);
}

void prueba_diffserv() {
    assert(dscp_af(1, Descarte::bajo) == 10 && dscp_af(4, Descarte::alto) == 38);  // AF11 y AF43
    const int ef = 0b101110;
    assert(ef == 46);
    Marcador m(1, 3, 6);
    std::map<Descarte, int> n;
    for (int i = 0; i < 8; ++i) ++n[m.marca(0, 1)];  // ráfaga de 8
    assert(n[Descarte::bajo] == 3 && n[Descarte::medio] == 3 && n[Descarte::alto] == 2);
    // RIO: con cola media 20, solo se descartan los que exceden el perfil.
    assert(rio(20, 30, 60, 0.02) == 0 && rio(20, 10, 30, 0.1) > 0);

    // WFQ con peso 1 frente a 4 (20 % para la clase premium): con carga del 10 %
    // espera poco; con el 30 %, la cola crece sin límite.
    auto espera = [](double carga) {
        std::mt19937 gen{2026};
        std::exponential_distribution<double> hueco(carga);
        std::vector<Paquete> p;
        for (double t = hueco(gen); t < 3000; t += hueco(gen)) p.push_back({0, 1, t});
        for (int i = 0; i < 3200; ++i) p.push_back({1, 1, 0.9 * i});
        std::stable_sort(p.begin(), p.end(), [](const Paquete& u, const Paquete& v) { return u.llegada < v.llegada; });
        sirve_gps(p, {0.2, 0.8}, 1);
        sirve_wfq(p, 1);
        double s = 0, k = 0;
        for (const Paquete& q : p)
            if (q.clase == 0) {
                s += q.inicio - q.llegada;
                ++k;
            }
        return s / k;
    };
    const double poca = espera(0.1), mucha = espera(0.3);
    std::cout << "Espera media de la clase premium (20 %): con carga 10 %, " << poca << "; con 30 %, " << mucha << '\n';
    assert(poca < 6 && mucha > 100);
}

int main() {
    prueba_ejemplos_wfq();
    prueba_cota_wfq();
    prueba_aislamiento();
    prueba_drr();
    prueba_jerarquia();
    prueba_prestamo();
    prueba_cubo();
    prueba_cola_del_cubo();
    prueba_parekh_gallager();
    prueba_reproduccion();
    prueba_rsvp();
    prueba_diffserv();
    std::cout << "Capítulo 9: todas las comprobaciones superadas\n";
}
