// Capítulo 1: fundamentos de redes.
// Fórmulas de rendimiento, multiplexación, congestión, encapsulación, jitter
// y un intercambio TCP en la propia máquina (Linux, macOS y Windows).
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

// ---------- Rendimiento (segundos, bits y bits/s) ----------
double propagacion(double metros, double v) { return metros / v; }
double transmision(double bits, double B) { return bits / B; }
double latencia(double metros, double v, double bits, double B, double cola) {
    return propagacion(metros, v) + transmision(bits, B) + cola;
}
double transferencia(double rtt, double bits, double B) { return rtt + bits / B; }
double rendimiento(double rtt, double bits, double B) { return bits / transferencia(rtt, bits, B); }

bool cerca(double a, double b, double rel = 1e-9) { return std::abs(a - b) <= rel * std::abs(b); }

// ---------- Multiplexación: turnos hasta vaciar todos los flujos ----------
int turnos_stdm(std::vector<int> paquetes) {
    int turnos = 0;
    int quedan = std::accumulate(paquetes.begin(), paquetes.end(), 0);
    for (std::size_t i = 0; quedan > 0; i = (i + 1) % paquetes.size()) {
        ++turnos;                                  // el turno se gasta aunque no haya datos
        if (paquetes[i] > 0) { --paquetes[i]; --quedan; }
    }
    return turnos;
}

// Turno rotatorio según demanda: devuelve qué flujo transmite en cada turno.
std::vector<std::size_t> estadistica(std::vector<int> paquetes) {
    std::vector<std::size_t> orden;
    int quedan = std::accumulate(paquetes.begin(), paquetes.end(), 0);
    for (std::size_t i = 0; quedan > 0; i = (i + 1) % paquetes.size())
        if (paquetes[i] > 0) { --paquetes[i]; --quedan; orden.push_back(i); }
    return orden;
}

// ---------- Congestión: cola FIFO finita que envía un paquete por turno ----------
struct Conteo { int enviados = 0, descartados = 0; std::size_t en_cola = 0; };
Conteo conmutador(const std::vector<int>& llegadas, std::size_t capacidad) {
    std::queue<int> cola;
    Conteo c;
    int id = 0;
    for (int n : llegadas) {
        for (int k = 0; k < n; ++k, ++id) {
            if (cola.size() < capacidad) cola.push(id);
            else ++c.descartados;
        }
        if (!cola.empty()) { cola.pop(); ++c.enviados; }
    }
    c.en_cola = cola.size();
    return c;
}

// ---------- Encapsulación: cabecera = clave (1 byte) + longitud (4 bytes, orden de red) ----------
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t kCabecera = 5;

Bytes encapsula(std::uint8_t clave, const Bytes& carga) {
    const auto n = static_cast<std::uint32_t>(carga.size());
    Bytes m{clave, static_cast<std::uint8_t>(n >> 24), static_cast<std::uint8_t>(n >> 16),
            static_cast<std::uint8_t>(n >> 8), static_cast<std::uint8_t>(n)};
    m.insert(m.end(), carga.begin(), carga.end());
    return m;
}
std::uint32_t longitud(const Bytes& cab) {
    return (std::uint32_t{cab[1]} << 24) | (std::uint32_t{cab[2]} << 16) |
           (std::uint32_t{cab[3]} << 8) | std::uint32_t{cab[4]};
}
std::optional<std::pair<std::uint8_t, Bytes>> desencapsula(const Bytes& m) {
    if (m.size() < kCabecera || longitud(m) != m.size() - kCabecera) return std::nullopt;
    return std::pair{m[0], Bytes(m.begin() + kCabecera, m.end())};
}
Bytes a_bytes(const std::string& s) { return Bytes(s.begin(), s.end()); }

// ---------- Jitter: ¿llega cada cuadro antes de su instante de reproducción? ----------
bool sin_cortes(const std::vector<double>& retardos, double periodo, double espera) {
    if (retardos.empty()) return true;
    const double inicio = retardos[0] + espera;
    for (std::size_t i = 0; i < retardos.size(); ++i) {
        const double t = static_cast<double>(i) * periodo;
        if (t + retardos[i] > inicio + t) return false;
    }
    return true;
}

// ---------- Sockets con RAII ----------
#ifdef _WIN32
using Descriptor = SOCKET;
const Descriptor kInvalido = INVALID_SOCKET;
void cierra(Descriptor d) { closesocket(d); }
struct Red {
    Red() { WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w) != 0) throw std::runtime_error("WSAStartup"); }
    ~Red() { WSACleanup(); }
    Red(const Red&) = delete;
    Red& operator=(const Red&) = delete;
};
#else
using Descriptor = int;
constexpr Descriptor kInvalido = -1;
void cierra(Descriptor d) { ::close(d); }
struct Red { Red() {} ~Red() {} };
#endif

class Socket {
    Descriptor d_;
public:
    explicit Socket(Descriptor d) : d_{d} { if (d_ == kInvalido) throw std::runtime_error("socket"); }
    Socket() : Socket(::socket(AF_INET, SOCK_STREAM, 0)) {}
    ~Socket() { if (d_ != kInvalido) cierra(d_); }
    Socket(Socket&& o) noexcept : d_{std::exchange(o.d_, kInvalido)} {}
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Descriptor get() const { return d_; }

    // TCP es un flujo de bytes: send y recv pueden tratar solo una parte.
    void envia(const Bytes& b) const {
        std::size_t hecho = 0;
        while (hecho < b.size()) {
            const auto n = ::send(d_, reinterpret_cast<const char*>(b.data() + hecho),
                                  static_cast<int>(b.size() - hecho), 0);
            if (n <= 0) throw std::runtime_error("send");
            hecho += static_cast<std::size_t>(n);
        }
    }
    Bytes recibe(std::size_t cuantos) const {
        Bytes b(cuantos);
        std::size_t hecho = 0;
        while (hecho < cuantos) {
            const auto n = ::recv(d_, reinterpret_cast<char*>(b.data() + hecho),
                                  static_cast<int>(cuantos - hecho), 0);
            if (n <= 0) throw std::runtime_error("recv");
            hecho += static_cast<std::size_t>(n);
        }
        return b;
    }
    Bytes recibe_mensaje() const {
        Bytes m = recibe(kCabecera);
        const Bytes carga = recibe(longitud(m));
        m.insert(m.end(), carga.begin(), carga.end());
        return m;
    }
};

void comprueba(int r, const char* que) { if (r != 0) throw std::runtime_error(que); }

Bytes eco_tcp(const Bytes& mensaje) {
    Socket pasivo;
    sockaddr_in dir{};
    dir.sin_family = AF_INET;
    dir.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    dir.sin_port = 0;                              // el sistema elige un puerto libre
    comprueba(::bind(pasivo.get(), reinterpret_cast<sockaddr*>(&dir), sizeof dir), "bind");
    comprueba(::listen(pasivo.get(), 5), "listen");
    socklen_t largo = sizeof dir;
    comprueba(::getsockname(pasivo.get(), reinterpret_cast<sockaddr*>(&dir), &largo), "getsockname");

    // La conexión queda pendiente en la cola de listen hasta que se llama a accept.
    Socket cliente;
    comprueba(::connect(cliente.get(), reinterpret_cast<sockaddr*>(&dir), sizeof dir), "connect");
    sockaddr_in remoto{};
    socklen_t largo_remoto = sizeof remoto;        // debe inicializarse antes de accept
    Socket conexion{::accept(pasivo.get(), reinterpret_cast<sockaddr*>(&remoto), &largo_remoto)};
    assert(conexion.get() != pasivo.get());        // accept devuelve un socket nuevo

    std::thread servidor([&conexion] {
        try { conexion.envia(conexion.recibe_mensaje()); }
        catch (const std::exception& e) { std::cerr << "servidor: " << e.what() << '\n'; }
    });
    Bytes respuesta;
    try {
        cliente.envia(mensaje);
        respuesta = cliente.recibe_mensaje();
    } catch (const std::exception& e) {
        std::cerr << "cliente: " << e.what() << '\n';
        ::shutdown(cliente.get(), 2);              // desbloquea al servidor
    }
    servidor.join();
    return respuesta;
}

int main() {
    // Latencia y transferencia (PD, 1.5.1 y 1.5.3).
    assert(cerca(transmision(8, 1e6), 8e-6) && cerca(transmision(8, 100e6), 0.08e-6));
    assert(cerca(transmision(25e6 * 8, 10e6), 20.0));
    assert(cerca(latencia(4e6, 2e8, 1e6, 1e9, 0.002), 0.020 + 0.001 + 0.002));
    assert(cerca(transferencia(0.1, 8e6, 1e9), 0.108));
    assert(cerca(rendimiento(0.1, 8e6, 1e9), 74.1e6, 1e-3));
    assert(rendimiento(0.1, 8e15, 1e9) > 0.999 * 1e9);          // tiende al ancho de banda
    assert(cerca(8e6 / (0.1 * 1e6), 80.0));                     // 80 RTT a 1 Mbps
    assert(cerca(0.1 * 1e9 / 8, 12.5e6));                       // 12,5 MB en la tubería

    // Producto retardo x ancho de banda (PD, 1.5.2).
    assert(cerca(2 * propagacion(50, 3e8) * 54e6, 18.0));
    assert(cerca(2 * propagacion(35e6, 3e8) * 1e9, 230e6, 0.02));
    assert(cerca(2 * propagacion(4e6, 2e8) * 10e9, 400e6));

    // Cifras del libro que no cuadran, recalculadas.
    assert(cerca(2 * 0.050 * 45e6, 4.5e6));                     // el libro: 5,5e6 bits
    assert(cerca(352.0 * 240 * 24 * 30, 60.8e6, 1e-3));         // el libro: 75 Mbps

    // D, 7.1.1 y ejercicio 9: almacenamiento y reenvío de M paquetes por N enlaces.
    const auto cadena = [](int m, int n, double t, double prop) {
        std::vector<double> libre(static_cast<std::size_t>(n), 0.0);
        double llegada = 0;
        for (int i = 0; i < m; ++i) {
            llegada = 0;
            for (double& l : libre) { l = std::max(l, llegada) + t; llegada = l + prop; }
        }
        return llegada;
    };
    assert(cerca(cadena(1, 2, 200, 40), 480) && cerca(cadena(2, 2, 100, 40), 380));
    for (int m = 1; m <= 6; ++m)
        for (int n = 1; n <= 6; ++n) assert(cerca(cadena(m, n, 1, 0), m + n - 1));

    // D, 7.3.1: bits enviados en total con una tasa de error de 1e-4.
    assert(cerca(1e6 / std::pow(1 - 1e-4, 1000), 1.105e6, 1e-3));
    assert(cerca(1e6 / std::pow(1 - 1e-4, 20000), 7.39e6, 1e-3));
    assert(cerca(0.1 * 1e9 / 8 / 1500, 8333, 1e-3));            // el libro: 800 paquetes

    // Solo el primer flujo tiene datos: STDM malgasta los turnos de los demás.
    assert(turnos_stdm({4, 0, 0}) == 10);                       // termina en el décimo turno
    assert(estadistica({4, 0, 0}).size() == 4);
    assert((estadistica({2, 1, 2}) == std::vector<std::size_t>{0, 1, 2, 0, 2}));
    assert(turnos_stdm({3, 3, 3}) == 9);                        // con carga pareja, empatan

    // Congestión: tres llegadas y un envío por turno, con cola de cuatro.
    const Conteo c = conmutador({3, 3, 3, 3}, 4);
    assert(c.enviados == 4 && c.descartados == 5 && c.en_cola == 3);
    assert(conmutador({1, 1, 1, 1}, 4).descartados == 0);

    // Encapsulación en dos capas (RRP dentro de HHP) y demultiplexación.
    const Bytes datos = a_bytes("hola");
    const Bytes hhp = encapsula(1, encapsula(7, datos));
    assert(hhp.size() == datos.size() + 2 * kCabecera);
    const auto rrp = desencapsula(hhp);
    assert(rrp && rrp->first == 1);
    const auto app = desencapsula(rrp->second);
    assert(app && app->first == 7 && app->second == datos);
    assert(!desencapsula(Bytes{1, 0, 0, 0, 9}));                // longitud incoherente

    // Jitter: basta esperar la diferencia entre las cotas de latencia.
    const std::vector<double> retardos{40, 55, 42, 70, 48};     // ms
    const auto [menor, mayor] = std::minmax_element(retardos.begin(), retardos.end());
    assert(!sin_cortes(retardos, 33, 0));
    assert(sin_cortes(retardos, 33, *mayor - *menor));

    // Un mensaje de 1 MB obliga a repetir send y recv.
    [[maybe_unused]] const Red red;
    const Bytes grande = encapsula(9, Bytes(1'000'000, 0x5A));
    assert(eco_tcp(grande) == grande);

    std::cout << "fundamentos: todas las comprobaciones superadas\n";
}
