// Capítulo 7: paso de mensajes.
// Sin compilador MPI disponible, se simulan p "procesos" con hilos y buzones, lo que basta para
// ilustrar los algoritmos de las operaciones colectivas y su modelo de coste alfa + beta*n.
// - Difusión ingenua frente a doblado recursivo: p-1 frente a ceil(log2 p) etapas.
// - Reducción en todos (allreduce) por doblado recursivo (mariposa).
// - Interbloqueo de envíos bloqueantes simétricos y su solución por paridad.
#include <barrier>
#include <bit>
#include <cassert>
#include <cmath>
#include <condition_variable>
#include <iostream>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

// Red de buzones: msg[(origen, destino)] guarda una cola de mensajes.
class Red {
    std::mutex m;
    std::condition_variable cv;
    std::map<std::pair<int, int>, std::vector<std::vector<double>>> buz;
public:
    void send(int de, int a, std::vector<double> datos) {
        { std::lock_guard lk{m}; buz[{de, a}].push_back(std::move(datos)); }
        cv.notify_all();
    }
    std::vector<double> recv(int de, int a) {
        std::unique_lock lk{m};
        cv.wait(lk, [&] { return !buz[{de, a}].empty(); });
        auto& q = buz[{de, a}];
        auto x = std::move(q.front());
        q.erase(q.begin());
        return x;
    }
};

template <typename F>
void spmd(int p, F cuerpo) {          // "mpirun -np p": lanza el mismo programa p veces
    std::vector<std::jthread> hs;
    for (int r = 0; r < p; ++r) hs.emplace_back(cuerpo, r);
}

double coste_difusion_ingenua(int p, double a, double b, double n) { return (p - 1) * (a + b * n); }
double coste_difusion_arbol(int p, double a, double b, double n) {
    return std::ceil(std::log2(p)) * (a + b * n);
}

int main() {
    const int p = 8;

    // 1. Difusión por doblado recursivo desde la raíz 0: en la etapa k, los rangos r < 2^k
    //    envían a r + 2^k. Se cuentan las etapas.
    {
        Red red;
        std::vector<std::vector<double>> recibido(p);
        std::vector<int> etapas(p, 0);
        spmd(p, [&](int r) {
            std::vector<double> buf;
            if (r == 0) buf = {3.14, 2.72};
            int k = 0;
            for (int d = 1; d < p; d <<= 1, ++k) {
                if (r < d && r + d < p) red.send(r, r + d, buf);
                else if (r >= d && r < 2 * d) { buf = red.recv(r - d, r); etapas[r] = k + 1; }
            }
            recibido[r] = buf;
        });
        for (int r = 0; r < p; ++r) assert((recibido[r] == std::vector<double>{3.14, 2.72}));
        int max_etapas = 0;
        for (int e : etapas) max_etapas = std::max(max_etapas, e);
        assert(max_etapas == std::bit_width(static_cast<unsigned>(p - 1)));   // ceil(log2 p) = 3
    }
    assert(coste_difusion_arbol(p, 1e-6, 1e-9, 1e6) < coste_difusion_ingenua(p, 1e-6, 1e-9, 1e6));

    // 2. Allreduce por mariposa: en la etapa k cada rango intercambia con r XOR 2^k.
    {
        Red red;
        std::vector<double> res(p);
        std::barrier sinc(p);
        spmd(p, [&](int r) {
            double v = r + 1;                       // contribución local
            for (int d = 1; d < p; d <<= 1) {
                int socio = r ^ d;
                red.send(r, socio, {v});            // envío con búfer (como el protocolo ansioso)
                v += red.recv(socio, r)[0];
                sinc.arrive_and_wait();
            }
            res[r] = v;
        });
        for (double x : res) assert(x == p * (p + 1) / 2.0);
    }

    // 3. Intercambio en anillo sin interbloqueo: con envíos síncronos (rendezvous), si todos
    //    envían antes de recibir se bloquean. Solución: los pares envían primero y los impares
    //    reciben primero. Aquí se modela el emparejamiento síncrono con una barrera por fase.
    {
        Red red;
        std::vector<double> de_izquierda(p);
        std::barrier fase(p);
        spmd(p, [&](int r) {
            int der = (r + 1) % p, izq = (r + p - 1) % p;
            for (int turno = 0; turno < 2; ++turno) {
                bool envio = (r % 2 == turno);
                if (envio) red.send(r, der, {static_cast<double>(r)});
                fase.arrive_and_wait();
                if (!envio) de_izquierda[r] = red.recv(izq, r)[0];
                fase.arrive_and_wait();
            }
        });
        for (int r = 0; r < p; ++r) assert(de_izquierda[r] == (r + p - 1) % p);
    }
    std::cout << "colectivas simuladas: difusión en " << std::bit_width(static_cast<unsigned>(p - 1))
              << " etapas para p=" << p << "; allreduce y anillo correctos\n";
}
