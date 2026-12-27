// Capítulo 2: enlaces directos.
// Codificación, entramado, detección de errores, ventana deslizante sobre un
// enlace con pérdidas y retroceso exponencial de Ethernet.
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>

// ---------- Codificación: los bits y las señales son cadenas de '0' y '1' ----------
std::string nrzi(const std::string& bits, char nivel = '0') {
    std::string s;
    for (char b : bits) {
        if (b == '1') nivel = nivel == '0' ? '1' : '0';
        s += nivel;
    }
    return s;
}
std::string inversa_nrzi(const std::string& s, char nivel = '0') {
    std::string bits;
    for (char c : s) { bits += c == nivel ? '0' : '1'; nivel = c; }
    return bits;
}
std::string manchester(const std::string& bits) {       // XOR con el reloj 01
    std::string s;
    for (char b : bits) s += b == '0' ? "01" : "10";
    return s;
}

const std::array<std::string, 16> k4b5b{
    "11110", "01001", "10100", "10101", "01010", "01011", "01110", "01111",
    "10010", "10011", "10110", "10111", "11010", "11011", "11100", "11101"};

std::size_t racha(const std::string& s, char c) {
    std::size_t mejor = 0, actual = 0;
    for (char x : s) { actual = x == c ? actual + 1 : 0; mejor = std::max(mejor, actual); }
    return mejor;
}
bool cumple_regla(const std::string& c) { return !c.starts_with("00") && !c.ends_with("000"); }
std::string binario(unsigned v, int n) {
    std::string s;
    for (int i = n - 1; i >= 0; --i) s += (v >> i) & 1U ? '1' : '0';
    return s;
}

// ---------- Entramado ----------
const std::string kBandera = "01111110";
std::string rellena_bits(const std::string& datos) {
    std::string s;
    int unos = 0;
    for (char b : datos) {
        s += b;
        unos = b == '1' ? unos + 1 : 0;
        if (unos == 5) { s += '0'; unos = 0; }
    }
    return s;
}
std::string trama_hdlc(const std::string& datos) { return kBandera + rellena_bits(datos) + kBandera; }

// Recibe lo que sigue a la bandera inicial; nullopt si hay error o falta el final.
std::optional<std::string> lee_hdlc(const std::string& s) {
    std::string datos;
    int unos = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (unos == 5) {
            if (s[i] == '0') { unos = 0; continue; }                 // relleno
            if (i + 1 < s.size() && s[i + 1] == '0' && datos.size() >= 6) {
                datos.resize(datos.size() - 6);                      // quita 011111 del final
                return datos;
            }
            return std::nullopt;                                     // 01111111: error
        }
        datos += s[i];
        unos = s[i] == '1' ? unos + 1 : 0;
    }
    return std::nullopt;
}

constexpr char kSTX = 0x02, kETX = 0x03, kDLE = 0x10;
std::string trama_bytes(const std::string& datos) {
    std::string s{kSTX};
    for (char c : datos) {
        if (c == kSTX || c == kETX || c == kDLE) s += kDLE;
        s += c;
    }
    return s + kETX;
}
std::optional<std::string> lee_bytes(const std::string& s) {
    if (s.empty() || s[0] != kSTX) return std::nullopt;
    std::string datos;
    for (std::size_t i = 1; i < s.size(); ++i) {
        if (s[i] == kETX) return datos;
        if (s[i] == kDLE && ++i == s.size()) break;
        datos += s[i];
    }
    return std::nullopt;
}

// ---------- Detección de errores ----------
std::uint16_t suma_internet(const std::vector<std::uint16_t>& palabras) {
    std::uint32_t s = 0;
    for (auto p : palabras) {
        s += p;
        if (s > 0xFFFF) s = (s & 0xFFFF) + 1;                        // acarreo circular
    }
    return static_cast<std::uint16_t>(~s);
}

// Resto de dividir los bits entre C(x); el divisor incluye el término x^k.
std::string resto(std::string bits, const std::string& divisor) {
    const std::size_t k = divisor.size() - 1;
    for (std::size_t i = 0; i + k < bits.size(); ++i)
        if (bits[i] == '1')
            for (std::size_t j = 0; j <= k; ++j) bits[i + j] = bits[i + j] == divisor[j] ? '0' : '1';
    return bits.substr(bits.size() - k);
}
std::string con_crc(const std::string& m, const std::string& divisor) {
    return m + resto(m + std::string(divisor.size() - 1, '0'), divisor);
}
// El mismo cálculo con un registro de desplazamiento de k bits.
std::uint32_t registro(const std::string& bits, std::uint32_t polinomio, int k) {
    const std::uint64_t alto = std::uint64_t{1} << k;
    std::uint64_t r = 0;
    for (char b : bits) {
        r = (r << 1) | static_cast<std::uint64_t>(b == '1');
        if (r & alto) r ^= alto | polinomio;
    }
    return static_cast<std::uint32_t>(r);
}

// ---------- Ventana deslizante ----------
// Tiempo discreto: emitir una trama cuesta un turno y propagarla, d turnos.
// El canal pierde tramas, pero no las reordena. Por el enlace solo viaja s mod N.
struct Config {
    int sws, rws, n;                       // ventanas y cantidad de números de secuencia
    int d = 4, plazo = 20;                 // propagación y temporizador
    bool confirma_duplicados = true;
    int limite = 100000;
};
struct Resultado { std::vector<int> entregado; bool termina = false; int turnos = 0; };
using Pierde = std::function<bool(bool es_ack, int cuenta)>;

Resultado ventana(int total, const Config& c, const Pierde& pierde) {
    struct EnVuelo { int llega, seq, dato; };
    std::deque<EnVuelo> ida, vuelta;
    std::map<int, int> vence;              // trama pendiente -> instante de retransmisión
    std::map<int, int> guardadas;          // receptor: número absoluto -> dato
    int lar = -1, lfs = -1, nfe = 0, enviadas = 0, acks = 0;
    Resultado r;

    for (int t = 0; t < c.limite; ++t) {
        while (!vuelta.empty() && vuelta.front().llega <= t) {       // emisor: ACK acumulativo
            const int avance = ((vuelta.front().seq - (lar + 1)) % c.n + c.n) % c.n;
            vuelta.pop_front();
            if (avance < lfs - lar)
                for (int i = 0; i <= avance; ++i) vence.erase(++lar);
        }
        if (lar == total - 1) { r.termina = true; r.turnos = t; return r; }

        while (!ida.empty() && ida.front().llega <= t) {             // receptor
            const EnVuelo f = ida.front();
            ida.pop_front();
            const int pos = ((f.seq - nfe) % c.n + c.n) % c.n;
            bool confirma = c.confirma_duplicados;
            if (pos < c.rws) {
                guardadas.emplace(nfe + pos, f.dato);
                for (auto it = guardadas.find(nfe); it != guardadas.end(); it = guardadas.find(nfe)) {
                    r.entregado.push_back(it->second);
                    guardadas.erase(it);
                    ++nfe;
                    confirma = true;
                }
            }
            if (confirma && nfe > 0 && !pierde(true, acks++))
                vuelta.push_back({t + c.d, (nfe - 1) % c.n, 0});
        }

        // Una transmisión por turno: primero lo vencido, después lo nuevo.
        int envia = -1;
        for (const auto& [s, v] : vence) if (v <= t) { envia = s; break; }
        if (envia < 0 && lfs - lar < c.sws && lfs + 1 < total) envia = ++lfs;
        if (envia >= 0) {
            vence[envia] = t + c.plazo;
            if (!pierde(false, enviadas++)) ida.push_back({t + 1 + c.d, envia % c.n, envia});
        }
    }
    r.turnos = c.limite;
    return r;
}
std::vector<int> hasta(int n) {
    std::vector<int> v;
    for (int i = 0; i < n; ++i) v.push_back(i);
    return v;
}

// ---------- Ethernet ----------
int espera_maxima(int colisiones) { return (1 << std::min(colisiones, 10)) - 1; }
// Colisiones hasta que una sola estación elige la ranura más temprana; -1 si se abandona.
int contienda(int estaciones, std::mt19937& gen) {
    for (int n = 1; n <= 16; ++n) {
        std::uniform_int_distribution<int> k(0, espera_maxima(n));
        std::vector<int> ranuras;
        for (int i = 0; i < estaciones; ++i) ranuras.push_back(k(gen));
        if (std::count(ranuras.begin(), ranuras.end(), *std::min_element(ranuras.begin(), ranuras.end())) == 1)
            return n;
    }
    return -1;
}

// Hamming de 8 + 4 bits (D, 7.4.2.1): paridad total y paridad por cada cifra de la posición.
std::string hamming(const std::string& d) {
    int p[4]{};
    for (unsigned i = 0; i < 8; ++i)
        if (d[i] == '1') { p[0] ^= 1; p[1] ^= i >> 2U & 1U; p[2] ^= i >> 1U & 1U; p[3] ^= i & 1U; }
    std::string s;
    for (int x : p) s += x ? '1' : '0';
    return s;
}
std::string corrige(std::string d, const std::string& codigo) {
    const std::string h = hamming(d);
    if (h[0] == codigo[0]) return d;
    std::size_t pos = 0;
    for (std::size_t i = 1; i < 4; ++i) pos = 2 * pos + (h[i] != codigo[i]);
    d[pos] = d[pos] == '0' ? '1' : '0';
    return d;
}

// Ventana fija W por `enlaces` enlaces de 1 paquete/s (D, 8.3.1): RTT de cada paquete.
std::vector<int> rtt_ventana(int w, int enlaces, int total) {
    std::vector<int> ack, rtt;
    int libre = 0;
    for (int i = 0; i < total; ++i) {
        const int envio = i < w ? 0 : ack[static_cast<std::size_t>(i - w)];
        libre = std::max(libre, envio) + 1;                          // sale del cuello de botella
        ack.push_back(libre + enlaces - 1);
        rtt.push_back(ack.back() - envio);
    }
    return rtt;
}

int main() {
    // Codificación.
    const std::string bits = "0010111101";
    assert(nrzi(bits) == "0011010110" && inversa_nrzi(nrzi(bits)) == bits);
    assert(manchester("01") == "0110");
    assert(racha(manchester("0000011111"), '0') <= 2 && racha(manchester("0000011111"), '1') <= 2);
    for (const auto& a : k4b5b) {
        assert(cumple_regla(a));
        for (const auto& b : k4b5b) assert(racha(a + b, '0') <= 3);
    }
    int cumplen = 0, incumplen = 0;
    for (unsigned v = 0; v < 32; ++v) {
        const auto s = binario(v, 5);
        if (std::find(k4b5b.begin(), k4b5b.end(), s) != k4b5b.end()) continue;
        if (s == "11111" || s == "00000" || s == "00100") continue;
        ++(cumple_regla(s) ? cumplen : incumplen);
    }
    assert(cumplen == 4 && incumplen == 9);                          // el libro: 6 y 7

    // Entramado: todas las cadenas de hasta 12 bits, y rachas largas de unos.
    for (int n = 0; n <= 12; ++n)
        for (unsigned v = 0; v < (1U << n); ++v) {
            const auto m = binario(v, n);
            assert(racha(rellena_bits(m), '1') <= 5);
            assert(lee_hdlc(trama_hdlc(m).substr(8)) == m);
        }
    assert(rellena_bits("1111111111") == "111110111110");
    assert(!lee_hdlc("0111111100"));                                 // siete unos: error
    const std::string raros{'a', kETX, kDLE, kSTX, 'b', kDLE};
    assert(lee_bytes(trama_bytes(raros)) == raros);
    assert(trama_bytes(raros).size() == raros.size() + 2 + 4);       // cuatro escapes

    // SONET: 810 bytes cada 125 us.
    assert(std::abs(810 * 8 / 125e-6 - 51.84e6) < 1 && std::abs(768 * 51.84 - 39813.12) < 1e-6);

    // Suma de Internet: al incluirla, la suma total queda en cero.
    std::vector<std::uint16_t> datos{0x4500, 0xFFFF, 0x1234, 0x8001};
    const auto suma = suma_internet(datos);
    auto recibido = datos;
    recibido.push_back(suma);
    assert(suma_internet(recibido) == 0);
    ++recibido[0];
    assert(suma_internet(recibido) != 0);
    --recibido[2];                                                   // dos errores que se compensan
    assert(suma_internet(recibido) == 0);

    // Suma en complemento a uno: orden de bytes, resto módulo 2^16 - 1 y acarreo diferido.
    for (int prueba = 0; prueba < 1000; ++prueba) {
        std::mt19937 g(static_cast<unsigned>(prueba));
        std::vector<std::uint16_t> a, b;
        std::uint32_t total = 0;
        for (int i = 0; i < 50; ++i) {
            const auto x = static_cast<std::uint16_t>(g());
            a.push_back(x);
            b.push_back(static_cast<std::uint16_t>(x << 8 | x >> 8));
            total += x;
        }
        const unsigned s = 0xFFFFU - suma_internet(a), t = 0xFFFFU - suma_internet(b);
        assert(t == ((s << 8U | s >> 8U) & 0xFFFFU) && s % 0xFFFFU == total % 0xFFFFU && s != 0);
        std::uint32_t plegada = (total >> 16U) + (total & 0xFFFFU);
        plegada = (plegada >> 16U) + (plegada & 0xFFFFU);
        assert(plegada == s);
    }

    // Hamming: se corrige cualquier bit de datos dañado.
    assert(hamming("10110010") == "0111" && corrige("10111010", "0111") == "10110010");
    for (unsigned v = 0; v < 256; ++v)
        for (std::size_t i = 0; i < 8; ++i) {
            const auto d = binario(v, 8);
            auto malo = d;
            malo[i] = malo[i] == '0' ? '1' : '0';
            assert(corrige(malo, hamming(d)) == d);
        }
    assert(resto("100110111100000", "1011") == "101");               // CRC de D, 7.4.1

    // CRC del ejemplo y detección exhaustiva en una trama de 11 bits.
    const std::string c3 = "1101";
    const auto p = con_crc("10011010", c3);
    assert(p == "10011010101" && resto(p, c3) == "000");
    assert(registro("10011010000", 0b101, 3) == 0b101);
    for (unsigned e = 1; e < (1U << 11); ++e) {
        const auto err = binario(e, 11);
        std::string q = p;
        for (std::size_t i = 0; i < q.size(); ++i) if (err[i] == '1') q[i] = q[i] == '0' ? '1' : '0';
        const bool detectado = resto(q, c3) != "000";
        assert(detectado == (resto(err, c3) != "000"));              // se escapa sii C divide a E
        if (err.rfind('1') - err.find('1') + 1 <= 3) assert(detectado);   // un bit y ráfagas <= k
    }
    // Con el factor (x + 1) se detecta todo número impar de errores: x^3 + x^2 + x + 1.
    for (unsigned e = 1; e < (1U << 11); ++e) {
        const auto err = binario(e, 11);
        if (std::count(err.begin(), err.end(), '1') % 2 == 1) assert(resto(err, "1111") != "000");
    }
    // Dos errores separados j posiciones: se escapan si C divide a x^j + 1.
    assert(resto("10000001", c3) == "000" && resto("1000001", c3) != "000");

    // CRC-32: división y registro coinciden, y se detecta una ráfaga de 31 bits.
    const std::uint32_t crc32 = 0x04C11DB7;
    const std::string c32 = "1" + binario(crc32, 32);
    std::mt19937 gen(2026);
    std::string mensaje;
    for (int i = 0; i < 12000; ++i) mensaje += gen() & 1U ? '1' : '0';
    auto trama = con_crc(mensaje, c32);
    assert(trama.substr(12000) == binario(registro(mensaje + std::string(32, '0'), crc32, 32), 32));
    assert(registro(trama, crc32, 32) == 0);
    for (std::size_t i = 5000; i < 5031; ++i) trama[i] = trama[i] == '0' ? '1' : '0';
    assert(registro(trama, crc32, 32) != 0);

    // Parada y espera frente a ventana: el ciclo sin pérdidas dura 1 + 2d = 9 turnos.
    const Pierde nunca = [](bool, int) { return false; };
    const auto lento = ventana(900, {.sws = 1, .rws = 1, .n = 2}, nunca);
    const auto rapido = ventana(900, {.sws = 9, .rws = 9, .n = 18}, nunca);
    assert(lento.termina && lento.turnos == 900 * 9);
    assert(rapido.termina && rapido.turnos == 900 + 8);
    assert(std::abs(1024 * 8 / 0.045 - 182e3) < 100);

    // Contraejemplo del libro: N = 8, SWS = RWS = 7 y se pierden los siete primeros ACK.
    const Pierde siete_acks = [](bool es_ack, int k) { return es_ack && k < 7; };
    const auto malo = ventana(20, {.sws = 7, .rws = 7, .n = 8}, siete_acks);
    assert(malo.entregado != hasta(20));
    assert(malo.entregado.at(7) == 0 || malo.entregado.at(8) == 0);  // reaparece una trama vieja
    assert(ventana(20, {.sws = 4, .rws = 4, .n = 8}, siete_acks).entregado == hasta(20));

    // Con la regla del teorema, ningún patrón de pérdidas al azar corrompe la entrega.
    for (int prueba = 0; prueba < 2000; ++prueba) {
        const Pierde azar = [&gen](bool, int) { return gen() % 10 < 3; };
        const Config c = prueba % 3 == 0   ? Config{.sws = 4, .rws = 4, .n = 8}
                         : prueba % 3 == 1 ? Config{.sws = 7, .rws = 1, .n = 8}
                                           : Config{.sws = 1, .rws = 1, .n = 2};
        const auto r = ventana(40, c, azar);
        assert(r.termina && r.entregado == hasta(40));
    }

    // Si el receptor no confirma duplicados, perder el último ACK bloquea al emisor.
    const Pierde ultimo_ack = [](bool es_ack, int k) { return es_ack && k == 9; };
    Config callado{.sws = 4, .rws = 4, .n = 8};
    callado.confirma_duplicados = false;
    const auto bloqueo = ventana(10, callado, ultimo_ack);
    assert(!bloqueo.termina && bloqueo.entregado == hasta(10));
    assert(ventana(10, {.sws = 4, .rws = 4, .n = 8}, ultimo_ack).termina);

    // Ventana fija: RTT = max(RTT0, W/B); con W = 6, el séptimo paquete tarda 6 s.
    for (int w = 1; w <= 12; ++w) {
        const auto r = rtt_ventana(w, 4, 200);
        assert(r.back() == std::max(4, w));
    }
    assert(rtt_ventana(6, 4, 7).back() == 6 && rtt_ventana(4, 4, 4).back() == 7);

    // Aloha: máximo de G exp(-2G) en 1/2, y aprovechamiento de la Ethernet clásica.
    const auto aloha = [](double g) { return g * std::exp(-2 * g); };
    for (int i = 0; i <= 300; ++i) assert(aloha(i / 100.0) <= aloha(0.5));
    const double e = std::exp(1.0);
    assert(std::abs(aloha(0.5) - 1 / (2 * e)) < 1e-12);
    const auto util = [e](double bytes) { return bytes / 64 / (bytes / 64 + 2 * e - 1); };
    assert(std::lround(100 * util(128)) == 31 && std::lround(100 * util(512)) == 64);
    assert(std::lround(100 * util(1500)) == 84);                     // el libro: 80

    // Ethernet.
    assert(std::abs(51.2e-6 * 10e6 - 512) < 1e-6 && (14 + 46 + 4) * 8 == 512);
    assert(espera_maxima(1) == 1 && espera_maxima(3) == 7 && espera_maxima(16) == 1023);
    int abandonos = 0;
    for (int i = 0; i < 1000; ++i) abandonos += contienda(20, gen) < 0;
    assert(abandonos == 0);

    std::cout << "enlaces: todas las comprobaciones superadas\n";
}
