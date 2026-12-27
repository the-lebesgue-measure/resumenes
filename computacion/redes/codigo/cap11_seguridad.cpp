// Capítulo 11: seguridad de los protocolos.
// SHA-256 y HMAC, cifrado con autenticación, ventana contra repeticiones,
// Needham-Schroeder y Kerberos, certificados, un TLS en miniatura, SAE, la
// apertura de WPA2, SCRAM, cortafuegos, reensamblado ambiguo y DNSSEC.
//
// Las claves públicas son de juguete (62 bits). Sirve para ver los protocolos;
// no debe usarse para proteger nada.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using u32 = std::uint32_t;
using u64 = std::uint64_t;

std::mt19937_64 azar(20261227);

// ---------- SHA-256 y HMAC (los textos se tratan como bytes) ----------

bool es_primo_chico(u32 n) {
    for (u32 d = 2; d * d <= n; ++d)
        if (n % d == 0) return false;
    return n > 1;
}

// Las constantes son los 32 primeros bits de la parte decimal de raíces de primos.
// Bastan los 53 bits de precisión de un double: la parte entera ocupa 5 como mucho.
u32 decimales_de_raiz(u32 primo, bool cubica) {
    const long double r = cubica ? std::cbrt(static_cast<long double>(primo)) : std::sqrt(static_cast<long double>(primo));
    return static_cast<u32>(static_cast<u64>((r - std::floor(r)) * 4294967296.0L));
}

struct Constantes {
    std::array<u32, 64> k{};
    std::array<u32, 8> h{};
    Constantes() {
        std::size_t n = 0;
        for (u32 p = 2; n < 64; ++p)
            if (es_primo_chico(p)) {
                if (n < 8) h[n] = decimales_de_raiz(p, false);
                k[n++] = decimales_de_raiz(p, true);
            }
    }
};
const Constantes constantes;

void comprime(std::array<u32, 8>& h, const std::string& bloque) {
    std::array<u32, 64> w{};
    for (std::size_t i = 0; i < 64; ++i) w[i / 4] = w[i / 4] << 8 | static_cast<unsigned char>(bloque[i]);
    for (std::size_t i = 16; i < 64; ++i) {
        const u32 a = w[i - 15], b = w[i - 2];
        w[i] = w[i - 16] + (std::rotr(a, 7) ^ std::rotr(a, 18) ^ (a >> 3)) + w[i - 7] +
               (std::rotr(b, 17) ^ std::rotr(b, 19) ^ (b >> 10));
    }
    std::array<u32, 8> v = h;
    for (std::size_t i = 0; i < 64; ++i) {
        const u32 s1 = std::rotr(v[4], 6) ^ std::rotr(v[4], 11) ^ std::rotr(v[4], 25);
        const u32 t1 = v[7] + s1 + ((v[4] & v[5]) ^ (~v[4] & v[6])) + constantes.k[i] + w[i];
        const u32 s0 = std::rotr(v[0], 2) ^ std::rotr(v[0], 13) ^ std::rotr(v[0], 22);
        const u32 t2 = s0 + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        v = {t1 + t2, v[0], v[1], v[2], v[3] + t1, v[4], v[5], v[6]};
    }
    for (std::size_t i = 0; i < 8; ++i) h[i] += v[i];
}

std::string de_entero(u64 v, int bytes = 8) {
    std::string s;
    for (int i = bytes - 1; i >= 0; --i) s += static_cast<char>(v >> (8 * i) & 0xff);
    return s;
}

std::string sha256(std::string m) {
    const u64 bits = 8 * m.size();
    m += static_cast<char>(0x80);
    while (m.size() % 64 != 56) m += '\0';
    m += de_entero(bits);
    std::array<u32, 8> h = constantes.h;
    for (std::size_t i = 0; i < m.size(); i += 64) comprime(h, m.substr(i, 64));
    std::string r;
    for (const u32 x : h) r += de_entero(x, 4);
    return r;
}

std::string hex(const std::string& s) {
    std::string r;
    for (const char c : s) {
        const auto b = static_cast<unsigned char>(c);
        r += "0123456789abcdef"[b >> 4];
        r += "0123456789abcdef"[b & 15];
    }
    return r;
}

std::string xor_con(std::string a, const std::string& b) {
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = static_cast<char>(a[i] ^ b[i % b.size()]);
    return a;
}

std::string hmac(std::string clave, const std::string& m) {
    if (clave.size() > 64) clave = sha256(clave);
    clave.resize(64, '\0');
    return sha256(xor_con(clave, "\x5c") + sha256(xor_con(clave, "\x36") + m));
}

// Une campos con su longitud, para que no puedan confundirse.
std::string une(const std::vector<std::string>& campos) {
    std::string r;
    for (const std::string& c : campos) r += de_entero(c.size(), 4) + c;
    return r;
}
std::vector<std::string> separa(const std::string& s) {
    std::vector<std::string> r;
    for (std::size_t i = 0; i + 4 <= s.size();) {
        std::size_t n = 0;
        for (std::size_t j = 0; j < 4; ++j) n = n << 8 | static_cast<unsigned char>(s[i + j]);
        i += 4;
        r.push_back(s.substr(i, n));
        i += n;
    }
    return r;
}

std::string nonce() { return de_entero(azar()); }

void prueba_hash() {
    assert(hex(sha256("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    assert(hex(sha256("")) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    // RFC 4231, caso 2.
    assert(hex(hmac("Jefe", "what do ya want for nothing?")) ==
           "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    // Un bit distinto a la entrada cambia cerca de la mitad de la salida.
    const std::string a = sha256("mensaje 0"), b = sha256("mensaje 1");
    int distintos = 0;
    for (std::size_t i = 0; i < a.size(); ++i) distintos += std::popcount(static_cast<unsigned char>(a[i] ^ b[i]));
    assert(distintos > 90 && distintos < 166);

    // Intentos para hallar otro mensaje con un resumen dado de n bits: 2^n de media,
    // no 2^(n-1). Se mide con el resumen truncado a 8 bits.
    double intentos = 0;
    constexpr int veces = 4000;
    for (int i = 0; i < veces; ++i) {
        const char objetivo = sha256("objetivo" + std::to_string(i))[0];
        for (int j = 0;; ++j) {
            ++intentos;
            if (sha256(std::to_string(i) + "/" + std::to_string(j))[0] == objetivo) break;
        }
    }
    std::cout << "Segundo mensaje con el mismo resumen de 8 bits: " << intentos / veces << " intentos de media\n";
    assert(intentos / veces > 240 && intentos / veces < 272);
}

// ---------- Cifrado y autenticación ----------

// Cifrado de flujo en modo contador, con HMAC como generador.
std::string cifra(const std::string& clave, const std::string& numero, std::string m) {
    for (std::size_t i = 0; i < m.size(); i += 32) {
        const std::string flujo = hmac(clave, numero + de_entero(i / 32));
        for (std::size_t j = 0; j < 32 && i + j < m.size(); ++j) m[i + j] = static_cast<char>(m[i + j] ^ flujo[j]);
    }
    return m;
}

// Cifrar y después autenticar; `visible` va en claro pero protegido.
std::string sella(const std::string& clave, const std::string& numero, const std::string& m, const std::string& visible = "") {
    const std::string c = cifra(hmac(clave, "cifrar"), numero, m);
    return c + hmac(hmac(clave, "autenticar"), une({visible, numero, c}));
}
std::optional<std::string> abre(const std::string& clave, const std::string& numero, const std::string& s,
                                const std::string& visible = "") {
    if (s.size() < 32) return std::nullopt;
    const std::string c = s.substr(0, s.size() - 32);
    if (hmac(hmac(clave, "autenticar"), une({visible, numero, c})) != s.substr(s.size() - 32)) return std::nullopt;
    return cifra(hmac(clave, "cifrar"), numero, c);
}

void prueba_cifrado() {
    const std::string k = "clave", n = nonce(), m = "Transfer $ 02000 to Mallory";
    std::string c = cifra(k, n, m);
    assert(cifra(k, n, c) == m);
    // Sin autenticación, se altera el texto claro sin conocer la clave.
    for (const std::size_t i : {11U, 12U}) c[i] = static_cast<char>(c[i] ^ '0' ^ '2');
    assert(cifra(k, n, c) == "Transfer $ 20000 to Mallory");
    // Con ella, cualquier cambio de un bit se detecta.
    const std::string s = sella(k, n, m, "cabecera");
    assert(abre(k, n, s, "cabecera") == m && !abre(k, n, s, "otra"));
    for (std::size_t bit = 0; bit < 8 * s.size(); ++bit) {
        std::string t = s;
        t[bit / 8] = static_cast<char>(t[bit / 8] ^ (1 << bit % 8));
        assert(!abre(k, n, t, "cabecera"));
    }
}

// ---------- Ventana contra repeticiones (ESP) ----------

class Ventana {
public:
    // Devuelve si el número es nuevo; solo se llama tras validar la integridad.
    bool acepta(u64 n) {
        if (n == 0) return false;
        if (n > mayor_) {
            const u64 salto = n - mayor_;
            vistos_ = salto >= 64 ? 0 : vistos_ << salto;
            vistos_ |= 1;
            mayor_ = n;
            return true;
        }
        const u64 atras = mayor_ - n;
        if (atras >= 64 || (vistos_ >> atras & 1) != 0) return false;
        vistos_ |= u64{1} << atras;
        return true;
    }

private:
    u64 mayor_ = 0;
    u64 vistos_ = 0;
};

void prueba_ventana() {
    Ventana v;
    assert(v.acepta(1) && v.acepta(2) && !v.acepta(2));
    assert(v.acepta(5) && v.acepta(4) && !v.acepta(4));  // desorden sí, repetición no
    assert(v.acepta(100) && !v.acepta(36) && v.acepta(37));
    // Contra un conjunto que lo recuerda todo.
    for (int ronda = 0; ronda < 200; ++ronda) {
        Ventana w;
        std::set<u64> vistos;
        u64 mayor = 0;
        for (int i = 0; i < 500; ++i) {
            const u64 n = 1 + static_cast<u64>(i) / 2 + azar() % 90;
            const bool nuevo = !vistos.contains(n) && n + 64 > mayor;
            assert(w.acepta(n) == nuevo);
            vistos.insert(n);
            mayor = std::max(mayor, n);
        }
    }
}

// ---------- Claves secretas: Needham-Schroeder y Kerberos ----------

// Bob acepta un billete cifrado con su clave maestra. Con vida limitada (Kerberos)
// comprueba la fecha; sin ella (Needham-Schroeder) no puede saber si es reciente.
struct Bob {
    std::string maestra;
    bool mira_fecha;
    u64 vida = 10;
    // Devuelve la clave de sesión si acepta a quien conoce la del billete.
    std::optional<std::string> atiende(const std::string& billete, const std::string& n0, u64 ahora,
                                       const std::string& clave_del_otro) const {
        const auto claro = abre(maestra, n0, billete);
        if (!claro) return std::nullopt;
        const auto campos = separa(*claro);  // clave de sesión, nombre, fecha
        const u64 fecha = std::stoull(campos[2]);
        if (mira_fecha && (ahora > fecha + vida || fecha > ahora + 1)) return std::nullopt;
        // Reto: Bob envía N2 cifrado y espera N2 + 1.
        const u64 n2 = azar() % 1000000;
        const std::string a = nonce(), b = nonce();
        const auto visto = abre(clave_del_otro, a, sella(campos[0], a, std::to_string(n2)));
        if (!visto) return std::nullopt;
        const auto vuelta = abre(campos[0], b, sella(clave_del_otro, b, std::to_string(std::stoull(*visto) + 1)));
        return vuelta == std::to_string(n2 + 1) ? std::optional(campos[0]) : std::nullopt;
    }
};

void prueba_kdc() {
    const std::string kb = "maestra de Bob";
    const auto billete = [&](const std::string& ks, u64 fecha, const std::string& n0) {
        return sella(kb, n0, une({ks, "Alice", std::to_string(fecha)}));
    };
    const Bob ns{kb, false}, kerberos{kb, true};
    const std::string n0 = nonce(), vieja = "clave de sesión de ayer";
    const std::string b = billete(vieja, 100, n0);
    assert(ns.atiende(b, n0, 100, vieja) && kerberos.atiende(b, n0, 100, vieja));
    assert(!ns.atiende(b, n0, 100, "otra clave"));  // sin la clave, el billete no sirve
    // Mucho después, un atacante ha averiguado la clave vieja y repite el billete.
    assert(ns.atiende(b, n0, 100000, vieja));         // el nonce de Bob no lo descubre
    assert(!kerberos.atiende(b, n0, 100000, vieja));  // la fecha, sí
}

// ---------- Aritmética modular y firmas de juguete ----------

u64 suma_mod(u64 a, u64 b, u64 m) { return a >= m - b ? a - (m - b) : a + b; }
u64 mul_mod(u64 a, u64 b, u64 m) {  // sin enteros de 128 bits
    u64 r = 0;
    for (a %= m; b != 0; b >>= 1) {
        if ((b & 1) != 0) r = suma_mod(r, a, m);
        a = suma_mod(a, a, m);
    }
    return r;
}
u64 pot_mod(u64 x, u64 e, u64 m) {
    u64 r = 1 % m;
    for (x %= m; e != 0; e >>= 1) {
        if ((e & 1) != 0) r = mul_mod(r, x, m);
        x = mul_mod(x, x, m);
    }
    return r;
}
u64 inverso(u64 a, u64 m) {  // Euclides extendido; exige mcd(a, m) = 1
    std::int64_t t = 0, t2 = 1;
    u64 r = m, r2 = a % m;
    while (r2 != 0) {
        const auto c = static_cast<std::int64_t>(r / r2);
        t = std::exchange(t2, t - c * t2);
        r = std::exchange(r2, r - static_cast<u64>(c) * r2);
    }
    return t < 0 ? m - static_cast<u64>(-t) : static_cast<u64>(t);
}
bool es_primo(u64 n) {  // Miller-Rabin, exacto para n < 2^64 con estas bases
    if (n < 2) return false;
    for (const u64 p : {2U, 3U, 5U, 7U, 11U, 13U, 17U, 19U, 23U, 29U, 31U, 37U})
        if (n % p == 0) return n == p;
    const int s = std::countr_zero(n - 1);
    for (const u64 a : {2U, 3U, 5U, 7U, 11U, 13U, 17U, 19U, 23U, 29U, 31U, 37U}) {
        u64 x = pot_mod(a, (n - 1) >> s, n);
        if (x == 1 || x == n - 1) continue;
        bool compuesto = true;
        for (int i = 1; i < s && compuesto; ++i) {
            x = mul_mod(x, x, n);
            compuesto = x != n - 1;
        }
        if (compuesto) return false;
    }
    return true;
}
u64 primo_al_azar(int bits, bool seguro = false) {  // seguro: (p-1)/2 también es primo
    for (;;) {
        const u64 p = (azar() >> (64 - bits)) | u64{1} << (bits - 1) | 1;
        if (es_primo(p) && (!seguro || es_primo((p - 1) / 2))) return p;
    }
}

struct Publica {
    u64 n = 0, e = 0;
    bool operator==(const Publica&) const = default;
};
struct Par {
    Publica pub;
    u64 d = 0;
};
Par genera() {
    constexpr u64 e = 65537;
    for (;;) {
        const u64 p = primo_al_azar(31), q = primo_al_azar(31), fi = (p - 1) * (q - 1);
        if (p != q && std::gcd(e, fi) == 1) return {{p * q, e}, inverso(e, fi)};
    }
}
u64 resumen(const std::string& m, u64 n) {
    u64 r = 0;
    for (const char c : sha256(m).substr(0, 8)) r = r << 8 | static_cast<unsigned char>(c);
    return r % n;
}
u64 firma(const Par& k, const std::string& m) { return pot_mod(resumen(m, k.pub.n), k.d, k.pub.n); }
bool verifica(const Publica& k, const std::string& m, u64 f) { return pot_mod(f, k.e, k.n) == resumen(m, k.n); }

void prueba_rsa() {
    const Par k = genera();
    const u64 f = firma(k, "pagar 10");
    assert(verifica(k.pub, "pagar 10", f) && !verifica(k.pub, "pagar 1000", f));
    // m^((p-1)(q-1)) = 1 mod n exige mcd(m, n) = 1; el descifrado funciona siempre.
    constexpr u64 p = 11, q = 17, n = p * q, fi = (p - 1) * (q - 1), e = 3;
    const u64 d = inverso(e, fi);
    assert(pot_mod(p, fi, n) != 1);
    for (u64 m = 0; m < n; ++m) {
        assert((pot_mod(m, fi, n) == 1) == (std::gcd(m, n) == 1));
        assert(pot_mod(pot_mod(m, e, n), d, n) == m);
    }
}

// ---------- Diffie-Hellman con un intermediario ----------

struct Grupo {
    u64 p = primo_al_azar(40, true);
    u64 g = 2;
    Grupo() {  // raíz primitiva: ni g^2 ni g^q valen 1
        while (pot_mod(g, 2, p) == 1 || pot_mod(g, (p - 1) / 2, p) == 1) ++g;
    }
    u64 exponente() const { return 2 + azar() % (p - 3); }
};
const Grupo grupo;

void prueba_dh() {
    const auto [p, g] = std::pair{grupo.p, grupo.g};
    const u64 a = grupo.exponente(), b = grupo.exponente(), c = grupo.exponente(), d = grupo.exponente();
    const u64 A = pot_mod(g, a, p), B = pot_mod(g, b, p), C = pot_mod(g, c, p), D = pot_mod(g, d, p);
    assert(pot_mod(B, a, p) == pot_mod(A, b, p));
    // Mallory sustituye ambos valores y comparte una clave con cada uno.
    assert(pot_mod(D, a, p) == pot_mod(A, d, p) && pot_mod(C, b, p) == pot_mod(B, c, p));
    assert(pot_mod(D, a, p) != pot_mod(C, b, p));
    // Si Bob firma su valor y Alice conoce su clave pública, el cambio se nota.
    const Par bob = genera();
    const u64 f = firma(bob, std::to_string(B));
    assert(verifica(bob.pub, std::to_string(B), f) && !verifica(bob.pub, std::to_string(D), f));
    // Ejemplo de Peterson y Davie: p = 5, g = 2, a = 3, b = 4.
    assert(pot_mod(2, 3, 5) == 3 && pot_mod(2, 4, 5) == 1 && pot_mod(1, 3, 5) == 1 && pot_mod(3, 4, 5) == 1);
}

// ---------- Certificados ----------

struct Certificado {
    std::string nombre, emisor;
    Publica clave;
    bool es_ca = false;
    int caduca = 0;
    int serie = 0;
    u64 sello = 0;
    std::string contenido() const {
        return une({nombre, emisor, std::to_string(clave.n), std::to_string(clave.e), es_ca ? "CA" : "", std::to_string(caduca),
                    std::to_string(serie)});
    }
};
Certificado certifica(const std::string& emisor, const Par& ca, Certificado c) {
    c.emisor = emisor;
    c.sello = firma(ca, c.contenido());
    return c;
}
// Un comodín cubre exactamente un nivel.
bool encaja(const std::string& patron, const std::string& nombre) {
    if (!patron.starts_with("*.")) return patron == nombre;
    const std::size_t punto = nombre.find('.');
    return punto != std::string::npos && punto > 0 && nombre.substr(punto) == patron.substr(1);
}

enum class Fallo { ninguno, nombre, caducado, revocado, firma, no_es_ca, raiz_desconocida };
using Raices = std::map<std::string, Publica>;

// cadena[0] es el del servidor; cada uno lo firma el siguiente y el último, una raíz.
Fallo valida(const std::vector<Certificado>& cadena, const std::string& nombre, int hoy, const Raices& raices,
             const std::set<int>& revocados = {}) {
    if (cadena.empty() || !encaja(cadena[0].nombre, nombre)) return Fallo::nombre;
    for (std::size_t i = 0; i < cadena.size(); ++i) {
        const Certificado& c = cadena[i];
        if (hoy > c.caduca) return Fallo::caducado;
        if (revocados.contains(c.serie)) return Fallo::revocado;
        if (i > 0 && !c.es_ca) return Fallo::no_es_ca;
        Publica k;
        if (i + 1 < cadena.size()) {
            if (cadena[i + 1].nombre != c.emisor) return Fallo::firma;
            k = cadena[i + 1].clave;
        } else {
            const auto r = raices.find(c.emisor);
            if (r == raices.end()) return Fallo::raiz_desconocida;
            k = r->second;
        }
        if (!verifica(k, c.contenido(), c.sello)) return Fallo::firma;
    }
    return Fallo::ninguno;
}

void prueba_certificados() {
    const Par ca1 = genera(), ca2 = genera(), sub = genera(), bob = genera(), mal = genera();
    const Raices raices{{"CA1", ca1.pub}, {"CA2", ca2.pub}};
    const Certificado cs = certifica("CA1", ca1, {.nombre = "Sub", .emisor = {}, .clave = sub.pub, .es_ca = true, .caduca = 900, .serie = 1});
    const Certificado cb = certifica("Sub", sub, {.nombre = "bob.int", .emisor = {}, .clave = bob.pub, .caduca = 400, .serie = 2});
    assert(valida({cb, cs}, "bob.int", 100, raices) == Fallo::ninguno);
    assert(valida({cb, cs}, "www.bob.int", 100, raices) == Fallo::nombre);
    assert(valida({cb, cs}, "bob.int", 500, raices) == Fallo::caducado);
    assert(valida({cb, cs}, "bob.int", 100, raices, {2}) == Fallo::revocado);
    assert(valida({cb}, "bob.int", 100, raices) == Fallo::raiz_desconocida);
    Certificado falso = cb;
    falso.clave = mal.pub;
    assert(valida({falso, cs}, "bob.int", 100, raices) == Fallo::firma);
    // Bob no puede emitir certificados con el suyo.
    const Certificado abuso = certifica("bob.int", bob, {.nombre = "banco.int", .emisor = {}, .clave = mal.pub, .caduca = 400, .serie = 3});
    assert(valida({abuso, cb, cs}, "banco.int", 100, raices) == Fallo::no_es_ca);
    assert(encaja("*.bob.int", "www.bob.int") && !encaja("*.bob.int", "bob.int") && !encaja("*.bob.int", "a.b.bob.int"));
    // Otra autoridad, engañada, certifica a Mallory: la validación no lo nota.
    const Certificado enganoso = certifica("CA2", ca2, {.nombre = "bob.int", .emisor = {}, .clave = mal.pub, .caduca = 400, .serie = 4});
    assert(valida({enganoso}, "bob.int", 100, raices) == Fallo::ninguno);
    // La anclada en la primera visita, sí.
    const Publica anclada = cb.clave;
    assert(anclada != enganoso.clave);
}

// ---------- TLS en miniatura (estilo 1.2 con Diffie-Hellman efímero) ----------

struct Claves {  // una por sentido y función, más los vectores iniciales
    std::array<std::string, 2> cifrar, autenticar, inicial;
};
Claves deriva(const std::string& maestra) {
    Claves k;
    for (std::size_t s = 0; s < 2; ++s) {
        const std::string lado = s == 0 ? "cliente" : "servidor";
        k.cifrar[s] = hmac(maestra, "cifrar " + lado);
        k.autenticar[s] = hmac(maestra, "autenticar " + lado);
        k.inicial[s] = hmac(maestra, "inicial " + lado).substr(0, 8);
    }
    return k;
}

// Registros: el número de secuencia entra en el HMAC pero no viaja.
class Registro {
public:
    Registro(const Claves& k, std::size_t sentido) : c_(k.cifrar[sentido]), a_(k.autenticar[sentido]), i_(k.inicial[sentido]) {}
    std::string envia(const std::string& m) {
        const std::string n = xor_con(i_, de_entero(numero_++));
        const std::string c = cifra(c_, n, m);
        return c + hmac(a_, n + c);
    }
    std::optional<std::string> recibe(const std::string& r) {
        const std::string n = xor_con(i_, de_entero(numero_));
        if (r.size() < 32 || hmac(a_, n + r.substr(0, r.size() - 32)) != r.substr(r.size() - 32)) return std::nullopt;
        ++numero_;
        return cifra(c_, n, r.substr(0, r.size() - 32));
    }

private:
    std::string c_, a_, i_;
    u64 numero_ = 0;
};

enum class Ataque { ninguno, degradar, cambiar_dh };
enum class Cierre { bien, certificado, firma, resumen, sin_acuerdo };
struct Sesion {
    Cierre cierre;
    std::string algoritmo;
    std::string maestra_cliente, maestra_servidor;
};

Sesion apertura(const std::vector<std::string>& cliente, const std::set<std::string>& servidor, const Par& clave,
                const std::vector<Certificado>& cadena, const std::string& nombre, const Raices& raices, Ataque ataque) {
    // ClientHello: algoritmos por orden de preferencia y nonce.
    const std::string nc = nonce();
    std::vector<std::string> ofrecidos = cliente;
    if (ataque == Ataque::degradar) ofrecidos = {cliente.back()};  // en claro: se puede alterar
    const std::string hola_enviado = une({une(cliente), nc}), hola_recibido = une({une(ofrecidos), nc});
    // ServerHello, certificado y valor de Diffie-Hellman firmado junto a los nonces.
    const auto elegido = std::ranges::find_if(ofrecidos, [&](const std::string& a) { return servidor.contains(a); });
    if (elegido == ofrecidos.end()) return {Cierre::sin_acuerdo, "", "", ""};
    const std::string ns = nonce();
    const u64 b = grupo.exponente();
    const std::string gb = std::to_string(pot_mod(grupo.g, b, grupo.p));
    const u64 f = firma(clave, une({nc, ns, gb}));
    std::string gb_visto = gb;
    if (ataque == Ataque::cambiar_dh) gb_visto = std::to_string(pot_mod(grupo.g, 12345, grupo.p));
    // El cliente comprueba y contesta.
    if (valida(cadena, nombre, 100, raices) != Fallo::ninguno) return {Cierre::certificado, *elegido, "", ""};
    if (!verifica(cadena[0].clave, une({nc, ns, gb_visto}), f)) return {Cierre::firma, *elegido, "", ""};
    const u64 a = grupo.exponente();
    const u64 ga = pot_mod(grupo.g, a, grupo.p);
    const auto maestra = [&](u64 previa) { return hmac(std::to_string(previa), nc + ns); };
    const std::string mc = maestra(pot_mod(std::stoull(gb_visto), a, grupo.p)), ms = maestra(pot_mod(ga, b, grupo.p));
    // Finished: resumen con clave de todo lo visto por cada lado.
    const std::string resto = une({*elegido, ns, gb, std::to_string(ga)});
    if (hmac(mc, hola_enviado + resto) != hmac(ms, hola_recibido + resto)) return {Cierre::resumen, *elegido, mc, ms};
    return {Cierre::bien, *elegido, mc, ms};
}

void prueba_tls() {
    const Par ca = genera(), web = genera(), mal = genera();
    const Raices raices{{"CA", ca.pub}};
    const std::vector<Certificado> cadena{certifica("CA", ca, {.nombre = "banco.int", .emisor = {}, .clave = web.pub, .caduca = 400, .serie = 7})};
    const std::vector<std::string> cliente{"fuerte", "medio", "débil"};
    const std::set<std::string> servidor{"medio", "débil"};
    const Sesion s = apertura(cliente, servidor, web, cadena, "banco.int", raices, Ataque::ninguno);
    assert(s.cierre == Cierre::bien && s.algoritmo == "medio" && s.maestra_cliente == s.maestra_servidor);
    const Sesion d = apertura(cliente, servidor, web, cadena, "banco.int", raices, Ataque::degradar);
    assert(d.cierre == Cierre::resumen && d.algoritmo == "débil");  // se descubre al final
    assert(apertura(cliente, servidor, web, cadena, "banco.int", raices, Ataque::cambiar_dh).cierre == Cierre::firma);
    // Un impostor puede copiar el certificado, pero no firmar con él.
    assert(apertura(cliente, servidor, mal, cadena, "banco.int", raices, Ataque::ninguno).cierre == Cierre::firma);
    assert(apertura(cliente, servidor, web, cadena, "tienda.int", raices, Ataque::ninguno).cierre == Cierre::certificado);
    assert(apertura({"raro"}, servidor, web, cadena, "banco.int", raices, Ataque::ninguno).cierre == Cierre::sin_acuerdo);
    // Cada sesión tiene otra clave maestra: nada guardado la reproduce.
    const Sesion t = apertura(cliente, servidor, web, cadena, "banco.int", raices, Ataque::ninguno);
    assert(t.maestra_cliente != s.maestra_cliente);

    const Claves k = deriva(s.maestra_cliente);
    Registro sale(k, 0), entra(k, 0), otro(k, 1);
    const std::string r1 = sale.envia("uno"), r2 = sale.envia("dos"), r3 = sale.envia("uno");
    assert(r1 != r3);               // el mismo texto se cifra distinto
    assert(!otro.recibe(r1));       // un registro no vale en el otro sentido
    assert(!entra.recibe(r2));      // desordenado
    assert(entra.recibe(r1) == "uno" && !entra.recibe(r1));  // repetido
    assert(entra.recibe(r2) == "dos" && entra.recibe(r3) == "uno");
}

// ---------- Contraseñas: SCRAM, SAE y WPA2 ----------

void prueba_scram() {
    const std::string cliente = sha256("contraseña"), guardada = sha256(cliente), reto = nonce();
    const auto acepta = [&](const std::string& respuesta) {
        return sha256(xor_con(respuesta, sha256(guardada + reto))) == guardada;
    };
    const std::string respuesta = xor_con(cliente, sha256(guardada + reto));
    assert(acepta(respuesta));
    assert(!acepta(xor_con(guardada, sha256(guardada + reto))));  // robar lo guardado no basta
    // Pero lo guardado más una escucha descubren la clave del cliente.
    assert(xor_con(respuesta, sha256(guardada + reto)) == cliente);
}

struct Sae {
    u64 p, q, pw, azaroso, mascara, escalar, elemento;
    Sae(const std::string& contrasena, u64 primo) : p(primo), q((primo - 1) / 2) {
        // Se eleva la semilla a (p-1)/q = 2, para que PW^q = 1.
        pw = pot_mod(2 + resumen(contrasena, p - 3), 2, p);
        azaroso = 1 + azar() % (q - 1);
        mascara = 1 + azar() % (q - 1);
        escalar = (azaroso + mascara) % q;
        elemento = inverso(pot_mod(pw, mascara, p), p);
    }
    u64 clave(const Sae& otro) const {
        return pot_mod(mul_mod(pot_mod(pw, otro.escalar, p), otro.elemento, p), azaroso, p);
    }
};

void prueba_sae() {
    for (int i = 0; i < 200; ++i) {
        const Sae a("secreta", grupo.p), b("secreta", grupo.p), c("otra", grupo.p);
        assert(pot_mod(a.pw, a.q, a.p) == 1);
        assert(a.clave(b) == b.clave(a) && a.clave(b) == pot_mod(a.pw, mul_mod(a.azaroso, b.azaroso, a.q), a.p));
        assert(a.clave(c) != c.clave(a));
    }
}

// Estación WPA2: instala la clave de sesión al recibir el tercer mensaje.
struct Estacion {
    std::string clave;
    bool corregida;
    u64 numero = 0;
    bool instalada = false;
    void tercer_mensaje() {
        if (instalada && corregida) return;  // una clave ya instalada no se reinstala
        instalada = true;
        numero = 0;
    }
    std::string envia(const std::string& m) { return cifra(clave, de_entero(++numero), m); }
};

void prueba_wpa2() {
    const auto ptk = [](const std::string& maestra, const std::string& na, const std::string& ns) {
        return hmac(maestra, une({na, ns, "MAC del punto", "MAC de la estación"}));
    };
    const std::string psk = sha256("frase de paso"), na = nonce(), ns = nonce();
    const std::string mensaje2 = une({ns, "mensaje 2"}), mic = hmac(ptk(psk, na, ns), mensaje2);
    // El punto de acceso, ya con ns, calcula lo mismo y comprueba la firma.
    assert(hmac(ptk(psk, na, ns), mensaje2) == mic && hmac(ptk(sha256("otra"), na, ns), mensaje2) != mic);
    // Repetir el tercer mensaje reinicia el contador y se repite el flujo de cifrado.
    for (const bool corregida : {false, true}) {
        Estacion e{ptk(psk, na, ns), corregida};
        e.tercer_mensaje();
        const std::string m1 = "texto conocido", m2 = "dato  secreto!";
        const std::string c1 = e.envia(m1);
        e.tercer_mensaje();
        const std::string c2 = e.envia(m2);
        assert((xor_con(xor_con(c1, c2), m1) == m2) == !corregida);
    }
}

// ---------- Cortafuegos ----------

struct Paquete {
    std::string origen;
    int puerto_o;
    std::string destino;
    int puerto_d;
    bool sale;         // de dentro afuera
    bool syn = false;  // abre conexión
};
struct Regla {
    std::string origen;
    int puerto_o;
    std::string destino;
    int puerto_d;
    bool permite;
    bool vale(const Paquete& p) const {
        const auto ip = [](const std::string& r, const std::string& x) { return r == "*" || r == x; };
        const auto pt = [](int r, int x) { return r == 0 || r == x; };
        return ip(origen, p.origen) && pt(puerto_o, p.puerto_o) && ip(destino, p.destino) && pt(puerto_d, p.puerto_d);
    }
};
class Cortafuegos {
public:
    Cortafuegos(std::vector<Regla> r, bool por_defecto, bool con_estado)
        : reglas_(std::move(r)), defecto_(por_defecto), estado_(con_estado) {}
    bool pasa(const Paquete& p) {
        if (p.sale) {
            if (estado_ && p.syn) abiertas_.insert({p.origen, p.puerto_o, p.destino, p.puerto_d});
            return true;
        }
        if (estado_ && abiertas_.contains({p.destino, p.puerto_d, p.origen, p.puerto_o})) return true;
        for (const Regla& r : reglas_)
            if (r.vale(p)) return r.permite;  // decide la primera que encaja
        return defecto_;
    }

private:
    std::vector<Regla> reglas_;
    bool defecto_, estado_;
    std::set<std::tuple<std::string, int, std::string, int>> abiertas_;
};

void prueba_cortafuegos() {
    const Paquete exacto{"192.12.13.14", 1234, "128.7.6.5", 80, false};
    Cortafuegos prohibe({{"192.12.13.14", 1234, "128.7.6.5", 80, false}}, true, false);
    assert(!prohibe.pasa(exacto) && prohibe.pasa({"192.12.13.14", 1235, "128.7.6.5", 80, false}));
    Cortafuegos permite({{"*", 0, "128.19.20.21", 25, true}}, false, false);
    assert(permite.pasa({"8.8.8.8", 999, "128.19.20.21", 25, false}) && !permite.pasa(exacto));
    // Respuesta a un puerto elegido por el cliente.
    const Paquete pide{"10.0.0.1", 50000, "9.9.9.9", 443, true, true}, responde{"9.9.9.9", 443, "10.0.0.1", 50000, false},
        ajeno{"6.6.6.6", 443, "10.0.0.1", 50000, false};
    Cortafuegos con({}, false, true), sin({}, false, false);
    assert(!con.pasa(responde) && con.pasa(pide) && con.pasa(responde) && !con.pasa(ajeno));
    assert(sin.pasa(pide) && !sin.pasa(responde));
    // Sin estado hay que abrir el puerto de origen 443, y entonces entra también el ajeno.
    Cortafuegos parche({{"*", 443, "*", 0, true}}, false, false);
    assert(parche.pasa(responde) && parche.pasa(ajeno));
    // El orden de las reglas importa.
    const Regla general{"*", 0, "10.0.0.5", 0, true}, particular{"6.6.6.6", 0, "10.0.0.5", 0, false};
    const Paquete p{"6.6.6.6", 1, "10.0.0.5", 22, false};
    assert(Cortafuegos({general, particular}, false, false).pasa(p) && !Cortafuegos({particular, general}, false, false).pasa(p));
}

// Reensamblado ambiguo: el detector y el destino pueden leer cosas distintas.
std::string reensambla(const std::vector<std::pair<std::size_t, std::string>>& segmentos, bool gana_el_primero) {
    std::map<std::size_t, char> m;
    for (const auto& [pos, s] : segmentos)
        for (std::size_t i = 0; i < s.size(); ++i)
            if (!gana_el_primero || !m.contains(pos + i)) m[pos + i] = s[i];
    std::string r;
    for (const auto& [pos, c] : m) r += c;
    return r;
}

void prueba_reensamblado() {
    // Los del texto: "help" en 1-4 y "armful" en 2-7.
    const std::vector<std::pair<std::size_t, std::string>> s{{1, "help"}, {2, "armful"}};
    assert(reensambla(s, true) == "helpful" && reensambla(s, false) == "harmful");
}

// ---------- DNSSEC ----------

struct Zona {
    std::string nombre;
    Par clave = genera();
    std::map<std::string, std::string> a{};               // nombre -> dirección
    std::map<std::string, std::pair<std::string, u64>> ds{};  // zona hija -> resumen de su clave y firma
    std::string publica() const { return une({nombre, std::to_string(clave.pub.n), std::to_string(clave.pub.e)}); }
    void delega(const Zona& hija) {
        const std::string h = sha256(hija.publica());
        ds[hija.nombre] = {h, firma(clave, une({"DS", hija.nombre, h}))};
    }
};
struct Respuesta {
    std::string direccion;
    u64 firma_a;
};
// Valida de la raíz hacia abajo: DS firmado por el padre = resumen de la clave de la hija.
bool valida_dns(const std::vector<const Zona*>& cadena, const Publica& ancla, const std::string& nombre, const Respuesta& r) {
    if (cadena.empty() || cadena[0]->clave.pub != ancla) return false;
    for (std::size_t i = 0; i + 1 < cadena.size(); ++i) {
        const auto d = cadena[i]->ds.find(cadena[i + 1]->nombre);
        if (d == cadena[i]->ds.end()) return false;  // cadena rota: isla de seguridad
        const auto& [h, f] = d->second;
        if (!verifica(cadena[i]->clave.pub, une({"DS", d->first, h}), f) || sha256(cadena[i + 1]->publica()) != h) return false;
    }
    return verifica(cadena.back()->clave.pub, une({"A", nombre, r.direccion}), r.firma_a);
}

void prueba_dnssec() {
    Zona raiz{"."}, com{"com"}, ejemplo{"example.com"}, falsa{"example.com"};
    raiz.delega(com);
    com.delega(ejemplo);
    const std::string www = "www.example.com";
    const auto firmada = [&](const Zona& z, const std::string& ip) { return Respuesta{ip, firma(z.clave, une({"A", www, ip}))}; };
    const Respuesta buena = firmada(ejemplo, "10.0.0.1");
    const Publica ancla = raiz.clave.pub;
    assert(valida_dns({&raiz, &com, &ejemplo}, ancla, www, buena));
    assert(!valida_dns({&raiz, &com, &ejemplo}, ancla, www, {"6.6.6.6", buena.firma_a}));     // caché envenenada
    assert(!valida_dns({&raiz, &com, &falsa}, ancla, www, firmada(falsa, "6.6.6.6")));         // zona suplantada
    const Zona sin_ds{"com"};
    assert(!valida_dns({&raiz, &sin_ds, &ejemplo}, ancla, www, buena));

    // NSEC: el hueco entre dos nombres consecutivos se firma por adelantado.
    const std::set<std::string> nombres{"@", "erl", "gateway", "www"};  // @ es la propia zona
    const auto hueco = [&](const std::string& n) {
        const auto s = nombres.upper_bound(n);
        const std::string sig = s == nombres.end() ? *nombres.begin() : *s;
        const std::string ant = s == nombres.begin() ? *nombres.rbegin() : *std::prev(s);
        return std::pair{ant, sig};
    };
    assert((hueco("foo") == std::pair<std::string, std::string>{"erl", "gateway"} && hueco("zeta").second == "@"));
    // Preguntando por el sucesor de cada nombre se recorre la zona entera.
    std::set<std::string> recorridos;
    for (std::string n = *nombres.begin(); recorridos.insert(n).second;) n = hueco(n).second;
    assert(recorridos == nombres);
}

void prueba_cuentas() {
    std::cout << "Contraseñas de 38 bits a 10^8 por segundo: " << std::exp2(38) / 1e8 / 60 << " minutos\n";
    std::cout << "WEP: probabilidad de que el primer byte delate la clave: " << std::pow(253.0 / 256, 252) << '\n';
    assert(std::abs(std::pow(253.0 / 256, 252) - 0.05) < 0.005);
    assert(60 * 65536 == 3932160);
    // Claves para N participantes: una por pareja, o una por participante con un KDC.
    constexpr int n = 1000;
    assert(n * (n - 1) / 2 == 499500);
    // ASLR: 16 bits de azar menos los 10 que ahorra una zona de aterrizaje de 1024 bytes.
    assert((1 << 16) / 1024 == 64);
}

int main() {
    prueba_hash();
    prueba_cifrado();
    prueba_ventana();
    prueba_kdc();
    prueba_rsa();
    prueba_dh();
    prueba_certificados();
    prueba_tls();
    prueba_scram();
    prueba_sae();
    prueba_wpa2();
    prueba_cortafuegos();
    prueba_reensamblado();
    prueba_dnssec();
    prueba_cuentas();
    std::cout << "Capítulo 11: todas las comprobaciones superadas\n";
}
