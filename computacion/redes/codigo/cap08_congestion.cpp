// Capítulo 8: control de congestión.
// Índice de Jain y repartos justos, competencia por una cola FIFO, simulador
// de TCP (Tahoe, Reno, NewReno, SACK y Vegas) sobre un cuello de botella, ley
// de la tasa de pérdida, AIMD, RED, ECN, CoDel, CUBIC, DCTCP y BBR.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <deque>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <vector>

using Vec = std::vector<double>;

bool cerca(double a, double b, double tol) { return std::abs(a - b) <= tol; }

// ---------- Medidas de justicia ----------

double indice_jain(const Vec& x) {
    const double suma = std::accumulate(x.begin(), x.end(), 0.0);
    double cuadrados = 0;
    for (double v : x) cuadrados += v * v;
    return suma * suma / (static_cast<double>(x.size()) * cuadrados);
}

// Reparto max-min: cada flujo usa un conjunto de enlaces. Se llenan todos a la
// vez y, cuando un enlace se agota, sus flujos quedan fijados.
Vec max_min(Vec capacidad, const std::vector<std::vector<int>>& rutas) {
    Vec tasa(rutas.size(), 0.0);
    std::vector<bool> fijo(rutas.size(), false);
    while (std::find(fijo.begin(), fijo.end(), false) != fijo.end()) {
        std::vector<int> activos(capacidad.size(), 0);
        for (std::size_t f = 0; f < rutas.size(); ++f)
            if (!fijo[f])
                for (int e : rutas[f]) ++activos[static_cast<std::size_t>(e)];
        double paso = std::numeric_limits<double>::infinity();
        for (std::size_t e = 0; e < capacidad.size(); ++e)
            if (activos[e] > 0) paso = std::min(paso, capacidad[e] / activos[e]);
        for (std::size_t e = 0; e < capacidad.size(); ++e) capacidad[e] -= paso * activos[e];
        for (std::size_t f = 0; f < rutas.size(); ++f) {
            if (fijo[f]) continue;
            tasa[f] += paso;
            for (int e : rutas[f])
                if (capacidad[static_cast<std::size_t>(e)] < 1e-9) fijo[f] = true;
        }
    }
    return tasa;
}

void prueba_justicia() {
    assert(cerca(indice_jain({3, 3, 3, 3}), 1.0, 1e-12));
    assert(cerca(indice_jain({1, 1, 0, 0, 0}), 2.0 / 5, 1e-12));  // k de n
    assert(indice_jain({1, 1, 1, 1.5}) < 1.0);

    // Enlaces A-R, B-R, C-R y R-D; el primero, de 200 kbps.
    const Vec r = max_min({200, 1000, 1000, 1000}, {{0, 3}, {1, 3}, {2, 3}});
    assert(cerca(r[0], 200, 1e-6) && cerca(r[1], 400, 1e-6) && cerca(r[2], 400, 1e-6));
    // Aparcamiento de tres enlaces: todos reciben la mitad.
    for (double v : max_min({1, 1, 1}, {{0, 1, 2}, {0}, {1}, {2}})) assert(cerca(v, 0.5, 1e-9));

    // Justicia proporcional en dos enlaces: x para A-C y 1-x para los otros.
    double mejor = 0, valor = -1e9;
    for (double x = 0.001; x < 1; x += 0.001) {
        const double u = std::log(x) + 2 * std::log(1 - x);
        if (u > valor) {
            valor = u;
            mejor = x;
        }
    }
    assert(cerca(mejor, 1.0 / 3, 1e-3));  // es un máximo, no un mínimo
    // Condición correcta: suma de (s-r)/r <= 0. Con r y s cambiados, falla.
    const Vec justo{1.0 / 3, 2.0 / 3, 2.0 / 3};
    bool falla_al_reves = false;
    for (double x = 0.01; x < 1; x += 0.01)
        for (double uso = 0.1; uso <= 1.0; uso += 0.1) {
            const Vec s{x * uso, (1 - x) * uso, (1 - x) * uso};
            double bien = 0, mal = 0;
            for (std::size_t i = 0; i < 3; ++i) {
                bien += (s[i] - justo[i]) / justo[i];
                mal += (justo[i] - s[i]) / s[i];
            }
            assert(bien <= 1e-9);
            falla_al_reves = falla_al_reves || mal > 0;
        }
    assert(falla_al_reves);

    // Potencia en M/M/1 (mu = 1): caudal/retardo = l(1-l), máxima en 1/2.
    double tope = 0, carga = 0;
    for (double l = 0.01; l < 1; l += 0.01)
        if (l * (1 - l) > tope) {
            tope = l * (1 - l);
            carga = l;
        }
    assert(cerca(carga, 0.5, 1e-9));
}

// ---------- Simulador de TCP sobre un cuello de botella ----------
// El enlace de salida de R sirve 1 paquete por unidad de tiempo. El viaje hasta
// R es instantáneo y el ACK tarda rtt-1 en volver: con la cola vacía, RTT = rtt.

enum class Tcp { fija, tahoe, reno, newreno, sack, vegas };

struct Paquete {
    std::size_t flujo;
    long num;
};
struct Ack {
    std::size_t flujo;
    long hasta;  // acumulativo: recibido todo hasta aquí
    std::set<long> sueltos;
};

struct Emisor {
    Tcp tipo = Tcp::newreno;
    long rtt = 100;
    double cwnd = 1;
    double umbral = 1e9;
    long una = 1;  // primero sin confirmar
    long sig = 1;  // siguiente que enviar
    int repetidos = 0;
    bool recuperando = false;
    long marca = 0;  // último enviado al detectar la pérdida
    long efs = 0;    // paquetes en vuelo estimados
    std::set<long> confirmados;   // SACK
    std::set<long> retransmitidos;
    long ultimo_avance = 0;
    int vencimientos = 0, perdidas = 0;
    std::map<long, long> enviado;  // para medir el RTT
    long rtt_min = std::numeric_limits<long>::max();
    long fin_vuelta = 1;
    std::vector<long> diario;  // números enviados, en orden
    // receptor
    std::set<long> recibido;
    long acumulado = 0;
};

class Red {
public:
    Red(std::size_t cola, long plazo) : tope_(cola), plazo_(plazo) {}
    std::vector<Emisor> flujos;
    std::set<long> perder;                 // pérdidas forzadas, una vez cada una
    std::vector<long> tirados;             // descartes por cola llena
    long ocupado = 0, entregados = 0;
    std::map<std::size_t, long> servidos;  // por flujo

    void avanza(long pasos) {
        if (reloj_ == 0)
            for (std::size_t f = 0; f < flujos.size(); ++f) transmite(f);
        for (long i = 0; i < pasos; ++i) paso();
    }
    std::size_t cola() const { return cola_.size(); }
    long reloj() const { return reloj_; }

private:
    std::size_t tope_;
    long plazo_;
    long reloj_ = 0;
    std::deque<Paquete> cola_;
    bool sirviendo_ = false;
    Paquete actual_{0, 0};
    std::map<long, std::vector<Ack>> acks_;

    void paso() {
        ++reloj_;
        if (sirviendo_) {
            ++ocupado;
            ++servidos[actual_.flujo];
            entrega(actual_);
            sirviendo_ = false;
        }
        if (!cola_.empty()) {
            actual_ = cola_.front();
            cola_.pop_front();
            sirviendo_ = true;
        }
        if (auto it = acks_.find(reloj_); it != acks_.end()) {
            const std::vector<Ack> lista = std::move(it->second);
            acks_.erase(it);
            for (const Ack& a : lista) recibe_ack(a);
        }
        for (std::size_t f = 0; f < flujos.size(); ++f)
            if (flujos[f].sig > flujos[f].una && reloj_ - flujos[f].ultimo_avance > plazo_) vence(f);
    }

    void entrega(const Paquete& p) {
        Emisor& e = flujos[p.flujo];
        e.recibido.insert(p.num);
        while (!e.recibido.empty() && *e.recibido.begin() <= e.acumulado + 1) {
            if (*e.recibido.begin() == e.acumulado + 1) ++e.acumulado;
            e.recibido.erase(e.recibido.begin());
        }
        acks_[reloj_ + e.rtt - 1].push_back({p.flujo, e.acumulado, e.recibido});
        // con rtt = 1 el ACK llega en este mismo paso, tras servir la cola
    }

    void envia(std::size_t f, long num) {
        Emisor& e = flujos[f];
        e.diario.push_back(num);
        if (e.enviado.contains(num))
            e.enviado[num] = -1;  // Karn: ambiguo, no se mide
        else
            e.enviado[num] = reloj_;
        if (perder.erase(num) > 0) return;
        if (!sirviendo_) {
            actual_ = {f, num};
            sirviendo_ = true;
        } else if (cola_.size() < tope_) {
            cola_.push_back({f, num});
        } else {
            tirados.push_back(num);
        }
    }

    void transmite(std::size_t f) {
        Emisor& e = flujos[f];
        const long ventana = std::max(1L, static_cast<long>(std::floor(e.cwnd + 1e-9)));
        if (e.recuperando && e.tipo == Tcp::sack) {
            while (true) {
                // En vuelo: lo no confirmado, salvo lo dado por perdido y no repetido.
                // Un hueco se da por perdido si hay 3 confirmados por encima.
                long vuelo = 0, hueco = -1;
                for (long n = e.una; n < e.sig; ++n) {
                    if (e.confirmados.contains(n)) continue;
                    const auto encima = std::distance(e.confirmados.upper_bound(n), e.confirmados.end());
                    if (encima >= 3 && !e.retransmitidos.contains(n)) {
                        if (hueco < 0) hueco = n;
                    } else {
                        ++vuelo;
                    }
                }
                if (vuelo >= ventana) return;
                if (hueco >= 0) {
                    e.retransmitidos.insert(hueco);
                    envia(f, hueco);
                } else {
                    envia(f, e.sig++);
                }
            }
        }
        if (e.recuperando) {
            while (e.efs < ventana) {
                envia(f, e.sig++);
                ++e.efs;
            }
            return;
        }
        while (e.sig < e.una + ventana) envia(f, e.sig++);
    }

    void crece(Emisor& e) {
        if (e.tipo == Tcp::fija) return;
        if (e.cwnd < e.umbral)
            e.cwnd += 1;
        else if (e.tipo != Tcp::vegas)
            e.cwnd += 1 / e.cwnd;
    }

    void ajusta_vegas(Emisor& e, long muestra) {
        if (e.tipo != Tcp::vegas || e.una <= e.fin_vuelta) return;
        e.fin_vuelta = e.sig;
        const double en_cola = e.cwnd * (1 - static_cast<double>(e.rtt_min) / static_cast<double>(muestra));
        if (en_cola > 5) {
            e.cwnd -= 1;
            e.umbral = 0;  // termina el arranque lento
        } else if (en_cola < 3 && e.cwnd >= e.umbral) {
            e.cwnd += 1;
        } else if (en_cola >= 3) {
            e.umbral = 0;
        }
    }

    void recibe_ack(const Ack& a) {
        Emisor& e = flujos[a.flujo];
        e.confirmados = a.sueltos;
        if (a.hasta >= e.una) {
            e.ultimo_avance = reloj_;
            long muestra = -1;
            if (auto it = e.enviado.find(a.hasta); it != e.enviado.end() && it->second >= 0)
                muestra = reloj_ - it->second;
            e.enviado.erase(e.enviado.begin(), e.enviado.upper_bound(a.hasta));
            e.una = a.hasta + 1;
            e.sig = std::max(e.sig, e.una);
            e.repetidos = 0;
            if (e.recuperando) {
                const bool parcial = a.hasta < e.marca;
                if (parcial && e.tipo == Tcp::newreno) {
                    // Falta justo el siguiente: -1 (perdido) -1 (como un repetido) +1 (repetición).
                    --e.efs;
                    envia(a.flujo, e.una);
                } else if (!parcial || e.tipo != Tcp::sack) {
                    e.recuperando = false;  // Reno sale también con un ACK parcial
                }
            } else {
                crece(e);
            }
            if (muestra > 0) {
                e.rtt_min = std::min(e.rtt_min, muestra);
                ajusta_vegas(e, muestra);
            }
        } else if (e.sig > e.una && e.tipo != Tcp::fija) {
            ++e.repetidos;
            if (e.recuperando) {
                --e.efs;
            } else if (e.repetidos == 3 && (e.una > e.marca || e.tipo == Tcp::reno)) {
                ++e.perdidas;
                e.umbral = std::max(2.0, std::floor(e.cwnd) / 2);
                e.marca = e.sig - 1;
                if (e.tipo == Tcp::tahoe) {
                    e.cwnd = 1;
                    e.sig = e.una;
                } else {
                    e.efs = e.sig - e.una - 3;
                    e.cwnd = e.umbral;
                    e.recuperando = true;
                    e.retransmitidos.clear();
                    e.retransmitidos.insert(e.una);
                    envia(a.flujo, e.una);
                }
            }
        }
        transmite(a.flujo);
    }

    void vence(std::size_t f) {
        Emisor& e = flujos[f];
        ++e.vencimientos;
        e.umbral = std::max(2.0, std::floor(e.cwnd) / 2);
        if (e.tipo != Tcp::fija) e.cwnd = 1;
        e.marca = e.sig - 1;
        e.sig = e.una;
        e.recuperando = false;
        e.repetidos = 0;
        e.ultimo_avance = reloj_;
        transmite(f);
    }
};

Emisor emisor(Tcp tipo, long rtt, double cwnd, double umbral, long primero = 1) {
    Emisor e;
    e.tipo = tipo;
    e.rtt = rtt;
    e.cwnd = cwnd;
    e.umbral = umbral;
    e.una = e.sig = primero;
    e.acumulado = primero - 1;
    e.marca = primero - 1;
    return e;
}

void prueba_arranque_lento() {
    // Cola de 100, ACK instantáneo: se pierden 203, 205, ..., 401.
    Red red(100, 1'000'000);
    red.flujos.push_back(emisor(Tcp::newreno, 1, 1, 1e9));
    red.avanza(100);
    assert(red.flujos[0].sig == 202 && red.cola() == 100 && red.tirados.empty());
    red.avanza(100);
    assert(red.flujos[0].sig == 402);
    assert(red.tirados.size() == 100 && red.tirados.front() == 203 && red.tirados.back() == 401);
}

void prueba_recuperacion_rapida() {
    {  // Ventana 10, se pierde el 10.
        Red red(1000, 1'000'000);
        red.perder = {10};
        red.flujos.push_back(emisor(Tcp::reno, 40, 10, 5, 9));
        red.avanza(400);
        const std::vector<long>& d = red.flujos[0].diario;
        const std::vector<long> esperado{9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 10, 20, 21, 22, 23, 24};
        assert(std::equal(esperado.begin(), esperado.end(), d.begin()));
        assert(red.flujos[0].vencimientos == 0 && red.flujos[0].perdidas == 1);
    }
    {  // NewReno: ventana 0..11, se pierden 1 y 4.
        Red red(1000, 1'000'000);
        red.perder = {1, 4};
        red.flujos.push_back(emisor(Tcp::newreno, 60, 12, 6, 0));
        red.avanza(600);
        const std::vector<long>& d = red.flujos[0].diario;
        const std::vector<long> esperado{12, 1, 13, 14, 15, 16, 4, 17, 18, 19, 20, 21, 22, 23};
        assert(std::equal(esperado.begin(), esperado.end(), d.begin() + 12));
        assert(red.flujos[0].vencimientos == 0);
    }
}

// Tiempo, en RTT, para confirmar 300 paquetes con k pérdidas en una ventana de 20.
double tiempo_con_perdidas(Tcp tipo, int k, int& vencimientos) {
    const long rtt = 100;
    Red red(1000, 3 * rtt);
    for (int i = 0; i < k; ++i) red.perder.insert(30 + 3L * i);
    red.flujos.push_back(emisor(tipo, rtt, 20, 10));
    while (red.flujos[0].una <= 300) red.avanza(1);
    vencimientos = red.flujos[0].vencimientos;
    return static_cast<double>(red.reloj()) / static_cast<double>(rtt);
}

void prueba_variantes() {
    std::cout << "RTT para 300 paquetes, con k perdidas en una ventana de 20:\n";
    const std::vector<std::pair<const char*, Tcp>> tipos{
        {"Tahoe  ", Tcp::tahoe}, {"Reno   ", Tcp::reno}, {"NewReno", Tcp::newreno}, {"SACK   ", Tcp::sack}};
    std::map<Tcp, Vec> t;
    std::map<Tcp, std::vector<int>> venc;
    for (const auto& [nombre, tipo] : tipos) {
        std::cout << "  " << nombre;
        for (int k = 0; k <= 5; ++k) {
            int v = 0;
            t[tipo].push_back(tiempo_con_perdidas(tipo, k, v));
            venc[tipo].push_back(v);
            std::cout << "  " << t[tipo].back() << " (" << v << ")";
        }
        std::cout << '\n';
    }
    // Una pérdida: las tres con recuperación rápida empatan. Con varias, Reno
    // acaba en vencimientos y NewReno no.
    assert(cerca(t[Tcp::reno][1], t[Tcp::newreno][1], 0.05));
    assert(cerca(t[Tcp::sack][1], t[Tcp::newreno][1], 0.15));
    assert(venc[Tcp::reno][3] > 0 && venc[Tcp::newreno][3] == 0 && venc[Tcp::sack][5] == 0);
    assert(t[Tcp::sack][5] < t[Tcp::newreno][5]);
}

// Fracción del tiempo en que el enlace está ocupado, en régimen permanente.
double utilizacion(Tcp tipo, long rtt, std::size_t cola, double cwnd) {
    Red red(cola, 20 * rtt);
    red.flujos.push_back(emisor(tipo, rtt, cwnd, cwnd));
    red.avanza(200 * rtt);
    const long antes = red.ocupado;
    const long tramo = 1000 * rtt;
    red.avanza(tramo);
    assert(red.flujos[0].vencimientos == 0);
    return static_cast<double>(red.ocupado - antes) / static_cast<double>(tramo);
}

void prueba_utilizacion() {
    std::cout << "Uso del enlace con 100 paquetes de transito y cola de 100, 49, 10, 2: ";
    Vec u;
    for (std::size_t c : {100UL, 49UL, 10UL, 2UL}) {
        u.push_back(utilizacion(Tcp::newreno, 100, c, 60));
        std::cout << u.back() << ' ';
    }
    std::cout << '\n';
    assert(u[0] > 0.995);
    assert(u[1] > 0.95 && u[1] < 0.98);
    assert(u[3] > 0.72 && u[3] < 0.78);
    const double vegas = utilizacion(Tcp::vegas, 100, 100, 60);
    std::cout << "  Vegas, cola de 100: " << vegas << '\n';
    assert(vegas > 0.999);
}

// ---------- Competencia por la cola ----------
// En equilibrio, el flujo i obtiene la fracción w_i/(Q+R_i) del enlace.
// Q es la solución de sum w_i/(Q+R_i) = 1 (ancho de banda 1).

double cola_equilibrio(const Vec& w, const Vec& r) {
    auto suma = [&](double q) {
        double s = 0;
        for (std::size_t i = 0; i < w.size(); ++i) s += w[i] / (q + r[i]);
        return s;
    };
    if (suma(0) <= 1) return 0;
    double a = 0, b = std::accumulate(w.begin(), w.end(), 0.0);
    for (int i = 0; i < 100; ++i) {
        const double m = (a + b) / 2;
        (suma(m) > 1 ? a : b) = m;
    }
    return a;
}

void prueba_competencia() {
    // Ventanas iguales, d_A = 2 d_B, d_B = d = Q/2: reparto 3/7 y 4/7.
    const double q0 = 40, d = 20;
    const double ra = 2 * (d + 2 * d), rb = 2 * (d + d);
    const double w = 1 / (1 / (q0 + ra) + 1 / (q0 + rb));
    const double q = cola_equilibrio({w, w}, {ra, rb});
    assert(cerca(q, q0, 1e-6));
    assert(cerca(w / (q + ra), 3.0 / 7, 1e-6));

    // Comprobación con paquetes: tres flujos de ventana fija.
    Red red(100'000, 1'000'000);
    const Vec vent{60, 60, 120}, rtts{50, 150, 100};
    for (std::size_t i = 0; i < 3; ++i)
        red.flujos.push_back(emisor(Tcp::fija, static_cast<long>(rtts[i]), vent[i], 0));
    red.avanza(20'000);
    const std::map<std::size_t, long> antes = red.servidos;
    red.avanza(100'000);
    const double qe = cola_equilibrio(vent, rtts);
    for (std::size_t i = 0; i < 3; ++i) {
        const double parte = static_cast<double>(red.servidos[i] - antes.at(i)) / 100'000;
        assert(cerca(parte, vent[i] / (qe + rtts[i]), 0.01));
    }
}

void prueba_vegas_contra_reno() {
    auto reparto = [](long rtt, std::size_t cola) {
        Red red(cola, 50 * rtt);
        red.flujos.push_back(emisor(Tcp::vegas, rtt, 4, 4));
        red.flujos.push_back(emisor(Tcp::newreno, rtt, 4, 4));
        red.avanza(3000 * rtt);
        const long v = red.servidos[0], n = red.servidos[1];
        red.avanza(6000 * rtt);
        return static_cast<double>(red.servidos[0] - v) /
               static_cast<double>(red.servidos[0] - v + red.servidos[1] - n);
    };
    const double grande = reparto(20, 40), pequena = reparto(220, 10);
    std::cout << "Parte de Vegas frente a NewReno: cola grande " << grande << ", pequena " << pequena << '\n';
    assert(grande < 0.25 && pequena > 0.35);
}

// ---------- Ley de la tasa de pérdida y AIMD ----------

double constante_regular(double alfa, double beta) {  // cwnd media * raíz(p)
    return std::sqrt(alfa * (2 - beta) / (2 * beta));
}

double constante_aleatoria(long dientes, std::mt19937& gen) {
    std::exponential_distribution<double> exp(1.0 / 10'000);
    double c = 100, paquetes = 0, vueltas = 0;
    for (long i = 0; i < dientes; ++i) {
        const double n = exp(gen);                    // paquetes del diente
        const double w = std::sqrt(c * c + 2 * n) - c;  // cw + w^2/2 = n
        paquetes += n;
        vueltas += w;
        c = (c + w) / 2;
    }
    return paquetes / vueltas * std::sqrt(static_cast<double>(dientes) / paquetes);
}

double alfa_amistosa(double beta) { return 3 * beta / (2 - beta); }

struct Reparto {
    double a, b;
};
// Pérdidas sincronizadas con techo sobre la suma. ra y rb, en pasos de reloj.
Reparto aimd_sincrono(double alfa_a, double alfa_b, int ra, int rb, double techo, long pasos) {
    double wa = 1, wb = 1, ta = 0, tb = 0;
    for (long t = 1; t <= pasos; ++t) {
        wa += alfa_a / ra;
        wb += alfa_b / rb;
        if (wa + wb > techo) {
            wa /= 2;
            wb /= 2;
        }
        if (t > pasos / 2) {
            ta += wa / ra;
            tb += wb / rb;
        }
    }
    return {ta / (ta + tb), tb / (ta + tb)};
}

void prueba_ley_perdida() {
    assert(cerca(constante_regular(1, 0.5), std::sqrt(1.5), 1e-12));
    std::mt19937 gen{2026};
    const double k = constante_aleatoria(2'000'000, gen);
    std::cout << "cwnd media = k/raiz(p): regular " << constante_regular(1, 0.5) << ", al azar " << k << '\n';
    assert(cerca(k, 1.3098, 0.003));

    assert(cerca(alfa_amistosa(1.0 / 8), 1.0 / 5, 1e-12));
    assert(cerca(alfa_amistosa(1.0 / 4), 3.0 / 7, 1e-12));
    assert(cerca(alfa_amistosa(0.3), 0.529, 1e-3));
    for (double b : {0.1, 0.2, 0.3, 0.5})  // amistosa = misma constante
        assert(cerca(constante_regular(alfa_amistosa(b), b), std::sqrt(1.5), 1e-12));
    // Equivalente de AIMD(1, 0.2), la respuesta de Veno: AIMD(3, 0.5), no 2.
    assert(cerca((2 - 0.2) / (3 * 0.2), 3.0, 1e-12));
    // Semivida de la diferencia con beta = 1/4: 2,41 pérdidas.
    assert(cerca(std::log(0.5) / std::log(0.75), 2.41, 0.01));

    // 10 Gbps, 100 ms y 1500 bytes: ventana de 83 333 y p de unas 2e-10.
    const double v = 10e9 * 0.1 / (1500 * 8);
    assert(cerca(v, 83333.3, 0.1) && cerca(1.5 / (v * v) * 1e10, 2.16, 0.01));

    // Reparto: iguales; el doble de incremento; el doble de RTT (razón 4).
    assert(cerca(aimd_sincrono(1, 1, 10, 10, 1000, 4'000'000).a, 0.5, 1e-6));
    assert(cerca(aimd_sincrono(2, 1, 10, 10, 1000, 4'000'000).a, 2.0 / 3, 1e-3));
    assert(cerca(aimd_sincrono(1, 1, 10, 20, 1000, 4'000'000).a, 4.0 / 5, 1e-3));
    assert(cerca(aimd_sincrono(1, 1, 10, 30, 1000, 4'000'000).a, 9.0 / 10, 1e-3));

    // DECbit con umbral de marca: +1 o x0,875 converge también a partes iguales.
    double x = 5, y = 60;
    for (int i = 0; i < 2000; ++i) {
        const bool marca = x + y > 100;
        x = marca ? 0.875 * x : x + 1;
        y = marca ? 0.875 * y : y + 1;
    }
    assert(indice_jain({x, y}) > 0.9999);
}

// ---------- Gestión activa de la cola ----------

class Red_temprana {  // RED
public:
    Red_temprana(double min, double max, double maxp, double peso, unsigned semilla)
        : min_(min), max_(max), maxp_(maxp), peso_(peso), gen_(semilla) {}
    double probabilidad() const {
        const double base = maxp_ * (media_ - min_) / (max_ - min_);
        const double resto = 1 - cuenta_ * base;
        return resto <= base ? 1.0 : base / resto;
    }
    bool descarta(double cola) {
        media_ = (1 - peso_) * media_ + peso_ * cola;
        if (media_ <= min_) {
            cuenta_ = 0;
            return false;
        }
        if (media_ >= max_) {
            cuenta_ = 0;
            return true;
        }
        if (std::uniform_real_distribution<double>(0, 1)(gen_) < probabilidad()) {
            cuenta_ = 0;
            return true;
        }
        ++cuenta_;
        return false;
    }
    void fija(double media, int cuenta) {
        media_ = media;
        cuenta_ = cuenta;
    }

private:
    double min_, max_, maxp_, peso_;
    double media_ = 0;
    int cuenta_ = 0;
    std::mt19937 gen_;
};

void prueba_red_temprana() {
    Red_temprana r(10, 20, 0.02, 1.0, 2026);
    r.fija(15, 0);
    assert(cerca(r.probabilidad(), 0.01, 1e-12));
    r.fija(15, 50);
    assert(cerca(r.probabilidad(), 0.02, 1e-12));
    r.fija(15, 99);
    assert(cerca(r.probabilidad(), 1.0, 1e-9));
    // Separación entre descartes: uniforme entre 1 y 100, frente a la geométrica.
    r.fija(15, 0);
    std::vector<int> saltos;
    int n = 0;
    while (saltos.size() < 100'000) {
        ++n;
        if (r.descarta(15)) {
            saltos.push_back(n);
            n = 0;
        }
    }
    const double media = std::accumulate(saltos.begin(), saltos.end(), 0.0) / 1e5;
    const auto juntos = std::count_if(saltos.begin(), saltos.end(), [](int s) { return s <= 10; });
    assert(*std::max_element(saltos.begin(), saltos.end()) <= 100);
    assert(cerca(media, 50.5, 0.5) && cerca(static_cast<double>(juntos) / 1e5, 0.10, 0.005));
    // Con probabilidad constante 1/50,5 serían 1-(1-p)^10 = 18 %.
    assert(cerca(1 - std::pow(1 - 1 / 50.5, 10), 0.18, 0.005));
}

// Receptor y emisor de ECN: el eco sigue hasta ver CWR; se reduce una vez.
struct EcnReceptor {
    bool eco = false;
    bool recibe(bool ce, bool cwr) {
        if (cwr) eco = false;
        if (ce) eco = true;
        return eco;
    }
};

void prueba_ecn() {
    EcnReceptor rec;
    double cwnd = 16;
    int reducciones = 0;
    long marca = -1;          // no volver a reducir hasta pasar este número
    std::deque<bool> vuelo;   // ECE de los ACK en camino, un RTT de 16 paquetes
    bool avisar = false;
    for (long n = 0; n < 64; ++n) {
        const bool ce = n >= 5 && n < 9;  // cuatro marcas en la misma ventana
        vuelo.push_back(rec.recibe(ce, avisar));
        avisar = false;
        if (vuelo.size() > 16) {
            const bool ece = vuelo.front();
            vuelo.pop_front();
            const long confirmado = n - 16;
            if (ece && confirmado > marca) {
                cwnd /= 2;
                ++reducciones;
                marca = n;
                avisar = true;
            }
        }
    }
    assert(reducciones == 1 && cwnd == 8 && !rec.eco);
}

// CoDel: descarta si el tiempo mínimo en cola supera el objetivo durante un
// intervalo; los descartes siguientes, a intervalo/raíz(n).
class CoDel {
public:
    static constexpr double objetivo = 5, intervalo = 100;  // ms
    bool descarta(double ahora, double espera) {
        if (espera < objetivo) {
            sobre_desde_ = -1;
            activo_ = false;
            return false;
        }
        if (sobre_desde_ < 0) sobre_desde_ = ahora;
        if (!activo_) {
            if (ahora - sobre_desde_ < intervalo) return false;
            activo_ = true;
            n_ = 1;
            proximo_ = ahora + intervalo;
            return true;
        }
        if (ahora < proximo_) return false;
        ++n_;
        proximo_ += intervalo / std::sqrt(n_);
        return true;
    }

private:
    double sobre_desde_ = -1, proximo_ = 0, n_ = 0;
    bool activo_ = false;
};

void prueba_codel() {
    // Una ráfaga que se vacía en menos de 100 ms no sufre descartes.
    CoDel rafaga;
    for (int t = 0; t < 90; ++t) assert(!rafaga.descarta(t, 90 - t));
    // Una cola persistente: 100, 200, 200+100/r2, +100/r3, ...
    CoDel fija;
    Vec cuando;
    for (int t = 0; t < 40'000 && cuando.size() < 4; ++t)
        if (fija.descarta(t / 100.0, 50)) cuando.push_back(t / 100.0);
    assert(cuando.size() == 4);
    assert(cerca(cuando[0], 100, 0.02) && cerca(cuando[1], 200, 0.02));
    assert(cerca(cuando[2], 270.7, 0.05) && cerca(cuando[3], 328.45, 0.05));

    // Tráfico constante un 10 % por encima del enlace (1 paquete/ms), sin
    // reacción del emisor: sin CoDel la cola crece sin fin; con él, no.
    auto espera_final = [](bool activo) {
        CoDel c;
        std::deque<double> cola;
        double llegada = 0, suma = 0;
        for (int t = 0; t < 60'000; ++t) {
            for (; llegada <= t; llegada += 1 / 1.1) cola.push_back(llegada);
            while (!cola.empty()) {
                const double llego = cola.front();
                cola.pop_front();
                if (activo && c.descarta(t, t - llego)) continue;
                if (t >= 50'000) suma += t - llego;
                break;
            }
        }
        return suma / 10'000;
    };
    const double con = espera_final(true), sin = espera_final(false);
    std::cout << "Espera con 110 % de carga: sin CoDel " << sin << " ms, con CoDel " << con << " ms\n";
    assert(sin > 4000 && con < sin / 4);
}

// ---------- Variantes para mucho ancho de banda ----------

struct Cubic {
    double wmax, c = 0.4, beta = 0.3;  // beta: fracción que se recorta
    double k() const { return std::cbrt(wmax * beta / c); }
    double w(double t) const { return c * std::pow(t - k(), 3) + wmax; }
};

void prueba_cubic() {
    const Cubic q{2000};
    assert(cerca(q.w(0), 0.7 * 2000, 1e-6) && cerca(q.w(q.k()), 2000, 1e-9));
    // De 2000 a 3000 desde el punto de inflexión: 13,57 s (Reno, 50 s con 50 ms).
    assert(cerca(std::cbrt(1000 / 0.4), 13.57, 0.01));
    // K = (Wmax/2)^(1/3) corresponde a beta = 0,2, no a 0,3.
    assert(cerca(Cubic{250, 0.4, 0.2}.k(), 5.0, 1e-9));
    assert(cerca(Cubic{250}.k(), 5.72, 0.01));
    // Uso medio entre pérdidas con cola despreciable: Reno 75 %, CUBIC más.
    const double k = q.k();
    double s = 0;
    for (int i = 0; i < 10'000; ++i) s += q.w(k * (i + 0.5) / 10'000);
    const double media = s / 10'000 / 2000;
    std::cout << "Uso medio de CUBIC con cola despreciable: " << media << " (Reno, 0.75)\n";
    assert(cerca(media, 1 - 0.3 / 4, 1e-3));  // 1 - beta/4
}

void prueba_otras_variantes() {
    // HighSpeed TCP: ajuste por (38, 1e-3) y (83000, 1e-7).
    const double e = std::log(83000.0 / 38) / std::log(1e4);
    assert(cerca(e, 0.835, 0.001) && cerca(38 * std::pow(1e-3, e), 0.12, 0.002));
    assert(cerca(0.23 * std::pow(83000, 0.4), 21, 0.5));
    // alfa = beta*h/w: 72,5 con beta = 0,1. La constante es 689, no 1378.
    const double w = 1e7 / 83000, h = 83000 / (1 - 0.05);
    assert(cerca(0.1 * h / w, 72.5, 0.1) && cerca(83000 / w, 689, 0.5));
    // H-TCP, un segundo después del umbral.
    assert(cerca(1 + 10 * 1.0 + 0.25, 11.25, 1e-12));

    // FAST: el punto fijo deja alfa paquetes en la cola.
    double cwnd = 10;
    const double bdp = 100, alfa = 30, gama = 0.5;  // enlace de 1 paquete/ms, 100 ms
    for (int i = 0; i < 2000; ++i) {
        const double rtt = std::max(bdp, cwnd);
        cwnd = (1 - gama) * cwnd + gama * (bdp / rtt * cwnd + alfa);
    }
    assert(cerca(cwnd - bdp, alfa, 1e-6));

    // Hybla: mismo caudal que un Reno de RTT0 si se suma rho^2 por RTT, no rho.
    const double rtt0 = 25, rtt = 500, rho = rtt / rtt0, t = 10'000;
    const double referencia = (t / rtt0) / rtt0;
    assert(cerca(t / rtt * rho * rho / rtt, referencia, 1e-9));
    assert(cerca(t / rtt * rho, t / rtt0, 1e-9));  // con rho se iguala cwnd

    // Compound: dc/dt = c^0,8 da c ~ t^5, área ~ t^6 y cwnd ~ p^(-5/6).
    auto diente = [](double tfin) {
        double area = 0;
        for (int i = 0; i < 100'000; ++i) area += std::pow((i + 0.5) / 1e5 * tfin / 5, 5) * tfin / 1e5;
        return area;
    };
    const double a1 = diente(10), a2 = diente(20);
    assert(cerca(std::log((a2 / 20) / (a1 / 10)) / std::log(a2 / a1), 5.0 / 6, 1e-6));
}

// Receptor de DCTCP con ACK retrasados: un ACK por cada cambio de marca.
struct DctcpReceptor {
    bool ce = false;
    int pendientes = 0;
    std::vector<std::pair<int, bool>> acks;  // (paquetes confirmados, ECE)
    void recibe(bool marca, int cada) {
        if (marca != ce) {
            if (pendientes > 0) acks.emplace_back(pendientes, ce);
            pendientes = 0;
            ce = marca;
        }
        if (++pendientes == cada) {
            acks.emplace_back(pendientes, ce);
            pendientes = 0;
        }
    }
};

void prueba_dctcp() {
    std::mt19937 gen{2026};
    std::bernoulli_distribution moneda(0.3);
    DctcpReceptor r;
    int marcados = 0, eco = 0, total = 0;
    for (int i = 0; i < 10'000; ++i) {
        const bool m = moneda(gen);
        marcados += m ? 1 : 0;
        r.recibe(m, 2);
    }
    if (r.pendientes > 0) r.acks.emplace_back(r.pendientes, r.ce);
    for (const auto& [n, ece] : r.acks) {
        total += n;
        eco += ece ? n : 0;
    }
    assert(total == 10'000 && eco == marcados);  // el emisor conoce la fracción exacta

    // Un solo flujo: Wmax = 2 D^2, muy por debajo de la oscilación de Reno.
    const double transito = 800;
    const double k = 0.25 + std::sqrt(1.0 / 16 + transito / 2);
    assert(cerca(k * k, transito / 2 + k / 2, 1e-9));
    double w = transito + k, fraccion = 1, wmin = 1e9, wmax = 0;
    for (int diente = 0; diente < 400; ++diente) {
        double marcadas = 0, enviadas = 0;
        while (true) {  // una vuelta por iteración; la última, marcada
            enviadas += w;
            if (w > transito + k) {
                marcadas = w;
                break;
            }
            w += 1;
        }
        fraccion = 0.9 * fraccion + 0.1 * marcadas / enviadas;
        if (diente > 200) wmax = std::max(wmax, w);
        w *= 1 - fraccion / 2;
        if (diente > 200) wmin = std::min(wmin, w);
    }
    std::cout << "DCTCP: ventana entre " << wmin << " y " << wmax << "; cola minima K = " << k << '\n';
    assert(cerca(wmax - wmin, std::sqrt(wmax / 2), 1.5));
}

void prueba_bbr() {
    // Ejemplo de BBR contra Reno: enlace de 2 paquetes/ms, RTT mínimo de 80 ms.
    std::deque<double> ultimas;  // caudal de las diez últimas vueltas
    auto anota = [&](double v) {
        ultimas.push_back(v);
        if (ultimas.size() > 10) ultimas.pop_front();
        return *std::max_element(ultimas.begin(), ultimas.end());
    };
    double bw = 0;
    for (int i = 0; i < 8; ++i) bw = anota(80 / 80.0);
    const double vuelo = 1.25 * 80, reno = 88, rtt = (vuelo + reno) / 2;
    bw = anota(vuelo / rtt);
    assert(cerca(rtt, 94, 1e-9) && cerca(bw, 1.064, 1e-3) && cerca(bw * 80, 85, 0.2));
    for (int i = 0; i < 9; ++i) bw = anota(0.9);
    assert(cerca(bw, 1.064, 1e-3));  // el máximo aún dura
    assert(cerca(anota(0.9), 0.9, 1e-12));
    // Sin competencia, el sondeo solo alarga la cola: el caudal no cambia.
    assert(cerca(1.25 * 160 / (1.25 * 160 / 2), 2.0, 1e-12));
    assert(cerca(2 / std::log(2.0), 2.89, 0.01));
}

int main() {
    std::cout << std::unitbuf;
    prueba_justicia();
    prueba_arranque_lento();
    prueba_recuperacion_rapida();
    prueba_variantes();
    prueba_utilizacion();
    prueba_competencia();
    prueba_vegas_contra_reno();
    prueba_ley_perdida();
    prueba_red_temprana();
    prueba_ecn();
    prueba_codel();
    prueba_cubic();
    prueba_otras_variantes();
    prueba_dctcp();
    prueba_bbr();
    std::cout << "Capítulo 8: todas las comprobaciones superadas\n";
}
