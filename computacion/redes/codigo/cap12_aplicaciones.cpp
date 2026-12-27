// Capítulo 12: aplicaciones.
// Correo (base64, MIME, SMTP), HTTP y sus cachés, DNS, SNMP, redes superpuestas,
// inundación, dispersión consistente, Pastry, enjambres y reparto en una CDN.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

template <class F>
bool falla(F f) {
    try {
        f();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// ---------- Correo ----------

const std::string alfabeto64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string a_base64(const std::string& s) {
    std::string r;
    for (std::size_t i = 0; i < s.size(); i += 3) {
        std::uint32_t grupo = 0;
        const std::size_t n = std::min<std::size_t>(3, s.size() - i);
        for (std::size_t j = 0; j < 3; ++j)
            grupo = grupo << 8 | (j < n ? static_cast<unsigned char>(s[i + j]) : 0U);
        for (std::size_t j = 0; j < 4; ++j) r += j <= n ? alfabeto64[grupo >> (18 - 6 * j) & 63U] : '=';
    }
    return r;
}

std::string de_base64(const std::string& s) {
    if (s.size() % 4 != 0) throw std::runtime_error("longitud de base64");
    std::string r;
    for (std::size_t i = 0; i < s.size(); i += 4) {
        std::uint32_t grupo = 0;
        std::size_t relleno = 0;
        for (std::size_t j = 0; j < 4; ++j) {
            if (s[i + j] == '=' && i + 4 == s.size() && j >= 2) {
                ++relleno;
                grupo <<= 6;
                continue;
            }
            const auto p = alfabeto64.find(s[i + j]);
            if (p == std::string::npos || relleno > 0) throw std::runtime_error("carácter ajeno a base64");
            grupo = grupo << 6 | static_cast<std::uint32_t>(p);
        }
        for (std::size_t j = 0; j + relleno < 3; ++j) r += static_cast<char>(grupo >> (16 - 8 * j) & 255U);
    }
    return r;
}

struct Mensaje {
    std::map<std::string, std::string> cabeceras;
    std::string cuerpo;
};

// Sirve para correo y para la parte de HTTP que sigue a la primera línea.
Mensaje analiza(const std::string& s) {
    Mensaje m;
    std::size_t p = 0;
    while (true) {
        const auto fin = s.find("\r\n", p);
        if (fin == std::string::npos) throw std::runtime_error("cabecera sin terminar");
        const std::string linea = s.substr(p, fin - p);
        p = fin + 2;
        if (linea.empty()) break;
        const auto dos = linea.find(": ");
        if (dos == std::string::npos) throw std::runtime_error("cabecera sin dos puntos");
        m.cabeceras[linea.substr(0, dos)] = linea.substr(dos + 2);
    }
    m.cuerpo = s.substr(p);
    return m;
}

std::string compone_multiparte(const std::vector<std::pair<std::string, std::string>>& partes, const std::string& frontera) {
    std::string r = "MIME-Version: 1.0\r\nContent-Type: multipart/mixed; boundary=" + frontera + "\r\n\r\n";
    for (const auto& [tipo, datos] : partes)
        r += "--" + frontera + "\r\nContent-Type: " + tipo + "\r\nContent-Transfer-Encoding: base64\r\n\r\n" + a_base64(datos) + "\r\n";
    return r + "--" + frontera + "--\r\n";
}

std::vector<std::pair<std::string, std::string>> separa_multiparte(const std::string& s) {
    const Mensaje m = analiza(s);
    const std::string& tipo = m.cabeceras.at("Content-Type");
    const std::string marca = "--" + tipo.substr(tipo.find("boundary=") + 9);
    std::vector<std::pair<std::string, std::string>> r;
    std::size_t p = m.cuerpo.find(marca);
    while (true) {
        p += marca.size();
        if (m.cuerpo.compare(p, 2, "--") == 0) return r;
        const auto q = m.cuerpo.find("\r\n" + marca, p);
        if (q == std::string::npos) throw std::runtime_error("parte sin terminar");
        const Mensaje parte = analiza(m.cuerpo.substr(p + 2, q - p - 2));
        r.emplace_back(parte.cabeceras.at("Content-Type"), de_base64(parte.cuerpo));
        p = q + 2;
    }
}

class ServidorSmtp {
public:
    explicit ServidorSmtp(std::set<std::string> usuarios) : usuarios_(std::move(usuarios)) {}

    // Devuelve el código de respuesta; durante DATA, 0 significa «sigue».
    int linea(const std::string& l) {
        if (en_datos_) {
            if (l == ".") {
                en_datos_ = false;
                for (const auto& u : destinos_) buzones[u].push_back(texto_);
                destinos_.clear();
                return 250;
            }
            texto_ += (l.starts_with('.') ? l.substr(1) : l) + "\n";
            return 0;
        }
        if (l.starts_with("HELO ")) return saludo_ = true, 250;
        if (!saludo_) return 503;
        if (l.starts_with("MAIL FROM:")) return remite_ = true, destinos_.clear(), 250;
        if (l.starts_with("RCPT TO:<") && remite_) {
            const std::string u = l.substr(9, l.size() - 10);
            if (!usuarios_.contains(u)) return 550;
            destinos_.push_back(u);
            return 250;
        }
        if (l == "DATA") {
            if (destinos_.empty()) return 503;
            en_datos_ = true;
            texto_.clear();
            return 354;
        }
        return l == "QUIT" ? 221 : 500;
    }

    std::map<std::string, std::vector<std::string>> buzones;

private:
    std::set<std::string> usuarios_;
    std::vector<std::string> destinos_;
    std::string texto_;
    bool saludo_ = false, remite_ = false, en_datos_ = false;
};

void prueba_correo() {
    assert(a_base64("Man") == "TWFu" && a_base64("Ma") == "TWE=" && a_base64("M") == "TQ==" && a_base64("").empty());
    std::mt19937 g(1);
    std::uniform_int_distribution<int> octeto(0, 255);
    for (std::size_t n = 0; n < 200; ++n) {
        std::string s(n, ' ');
        for (char& c : s) c = static_cast<char>(octeto(g));
        assert(a_base64(s).size() == (n + 2) / 3 * 4 && de_base64(a_base64(s)) == s);
    }
    assert(falla([] { de_base64("TW=u"); }) && falla([] { de_base64("TWF"); }) && falla([] { de_base64("TW\nu"); }));

    const std::vector<std::pair<std::string, std::string>> partes{{"text/plain", "Bob,\naquí va la imagen."}, {"image/jpeg", std::string("\xff\xd8\x00\x10", 4)}};
    assert(separa_multiparte(compone_multiparte(partes, "417CA6E2")) == partes);

    ServidorSmtp s({"Alice@systemsapproach.org"});
    assert(s.linea("MAIL FROM:<Bob@cs.princeton.edu>") == 503);
    assert(s.linea("HELO cs.princeton.edu") == 250 && s.linea("MAIL FROM:<Bob@cs.princeton.edu>") == 250);
    assert(s.linea("RCPT TO:<Alice@systemsapproach.org>") == 250 && s.linea("RCPT TO:<Tom@systemsapproach.org>") == 550);
    assert(s.linea("DATA") == 354);
    // Una línea del mensaje que sea solo un punto se envía como «..».
    for (const std::string l : {"Hola", "..", "QUIT"}) assert(s.linea(l) == 0);
    assert(s.linea(".") == 250 && s.linea("QUIT") == 221);
    assert(s.buzones.at("Alice@systemsapproach.org") == std::vector<std::string>{"Hola\n.\nQUIT\n"} && s.buzones.size() == 1);
}

// ---------- HTTP ----------

struct Pagina {
    std::string texto;
    int modificada = 0;
};

struct Servidor {
    std::map<std::string, Pagina> paginas;
    int duracion = 10;  // segundos hasta Expires
    int completas = 0, sin_cambios = 0;

    struct Respuesta {
        int codigo;
        std::string texto;
        int caduca, modificada;
    };
    Respuesta get(const std::string& url, int ahora, std::optional<int> si_modificada_desde) {
        const auto it = paginas.find(url);
        if (it == paginas.end()) return {404, "", ahora, 0};
        if (si_modificada_desde && it->second.modificada <= *si_modificada_desde) {
            ++sin_cambios;
            return {304, "", ahora + duracion, it->second.modificada};
        }
        ++completas;
        return {200, it->second.texto, ahora + duracion, it->second.modificada};
    }
};

struct Cache {
    struct Entrada {
        std::string texto;
        int caduca, modificada;
    };
    std::map<std::string, Entrada> entradas;
    int aciertos = 0;

    std::string get(Servidor& s, const std::string& url, int ahora) {
        const auto it = entradas.find(url);
        if (it != entradas.end() && ahora < it->second.caduca) {
            ++aciertos;
            return it->second.texto;
        }
        const auto r = s.get(url, ahora, it == entradas.end() ? std::nullopt : std::optional<int>(it->second.modificada));
        if (r.codigo == 404) return "";
        if (r.codigo == 304) {
            it->second.caduca = r.caduca;
            return it->second.texto;
        }
        entradas[url] = {r.texto, r.caduca, r.modificada};
        return r.texto;
    }
};

// Idas y vueltas para una página con k objetos, pedidos uno tras otro.
int rtt_http10(int k) { return 2 * (k + 1); }
int rtt_persistente(int k) { return 1 + (k + 1); }
int rtt_multiplexado(int k) { return 1 + 1 + (k > 0 ? 1 : 0); }

void prueba_http() {
    const std::string peticion = "GET /index.html HTTP/1.1\r\nHost: www.cs.princeton.edu\r\n\r\n";
    const auto fin = peticion.find("\r\n");
    assert(peticion.substr(0, fin) == "GET /index.html HTTP/1.1");
    assert(analiza(peticion.substr(fin + 2)).cabeceras.at("Host") == "www.cs.princeton.edu");
    assert(falla([] { analiza("Host: x\r\n"); }) && falla([] { analiza("sin separador\r\n\r\n"); }));

    assert(rtt_http10(1) == 4);  // la figura de PD: dos para conectar y dos para pedir
    assert(rtt_http10(12) == 26 && rtt_persistente(12) == 14 && rtt_multiplexado(12) == 3);
    std::cout << "Página con 12 objetos: " << rtt_http10(12) << " idas y vueltas con HTTP/1.0, " << rtt_persistente(12)
              << " con conexión persistente, " << rtt_multiplexado(12) << " si se piden a la vez\n";

    Servidor s;
    s.paginas["/a"] = {"uno", 0};
    Cache c;
    assert(c.get(s, "/a", 0) == "uno" && c.get(s, "/a", 9) == "uno" && s.completas == 1 && c.aciertos == 1);
    assert(c.get(s, "/a", 10) == "uno" && s.sin_cambios == 1 && s.completas == 1);
    s.paginas["/a"] = {"dos", 12};
    assert(c.get(s, "/a", 15) == "uno");  // aún vigente: la caché sirve una copia vieja
    assert(c.get(s, "/a", 20) == "dos" && s.completas == 2);
    assert(c.get(s, "/no", 0).empty());
}

// ---------- DNS ----------

struct Registro {
    std::string nombre, tipo, valor;
    int ttl;
    auto operator<=>(const Registro&) const = default;
};

bool dentro(const std::string& nombre, const std::string& zona) {
    return zona.empty() || nombre == zona || nombre.ends_with("." + zona);
}

struct Autoritativo {
    std::string zona;
    std::vector<Registro> registros;
    int ttl_negativo = 60;
    std::vector<std::string> preguntas;  // lo que ha llegado a saber

    struct Respuesta {
        enum Clase { respuesta, delegacion, no_existe } clase;
        std::vector<Registro> registros;
    };
    Respuesta consulta(const std::string& nombre) {
        preguntas.push_back(nombre);
        for (const auto& r : registros)
            if (r.tipo == "NS" && r.nombre != zona && dentro(nombre, r.nombre)) {
                std::vector<Registro> v{r};
                for (const auto& a : registros)
                    if (a.tipo == "A" && a.nombre == r.valor) v.push_back(a);
                return {Respuesta::delegacion, v};
            }
        std::vector<Registro> v;
        bool existe = false;
        for (const auto& r : registros) {
            if (r.nombre == nombre && (r.tipo == "A" || r.tipo == "CNAME")) v.push_back(r);
            existe = existe || dentro(r.nombre, nombre);
        }
        return {existe ? Respuesta::respuesta : Respuesta::no_existe, v};
    }
};

class Resolutor {
public:
    Resolutor(std::map<std::string, Autoritativo*> red, bool minimiza) : red_(std::move(red)), minimiza_(minimiza) {}

    int consultas = 0;

    std::vector<std::string> resuelve(const std::string& nombre, int ahora, int nivel = 0) {
        if (nivel > 8) throw std::runtime_error("demasiados alias");
        if (const auto n = negativas_.find(nombre); n != negativas_.end() && ahora < n->second) return {};
        for (auto registros = busca(nombre, "A", ahora); !registros.empty();) {
            std::vector<std::string> r;
            for (const auto& x : registros) r.push_back(x.valor);
            return r;
        }
        if (const auto alias = busca(nombre, "CNAME", ahora); !alias.empty()) return resuelve(alias[0].valor, ahora, nivel + 1);

        std::string zona, servidor = "198.41.0.4";  // la raíz se conoce de antemano
        for (const auto& [clave, v] : cache_)       // el corte de zona más profundo que siga vigente
            if (clave.second == "NS" && dentro(nombre, clave.first) && clave.first.size() > zona.size()) {
                const auto ns = busca(clave.first, "NS", ahora);
                const auto a = ns.empty() ? ns : busca(ns[0].valor, "A", ahora);
                if (!a.empty()) zona = clave.first, servidor = a[0].valor;
            }
        std::string pregunta = minimiza_ ? alarga(zona, nombre) : nombre;
        for (int paso = 0; paso < 20; ++paso) {
            ++consultas;
            Autoritativo& s = *red_.at(servidor);
            const auto r = s.consulta(pregunta);
            if (r.clase == Autoritativo::Respuesta::delegacion) {
                for (const auto& x : r.registros)
                    if (dentro(x.nombre, zona)) guarda(x, ahora);  // se ignora lo ajeno a la zona
                zona = r.registros[0].nombre;
                const auto a = busca(r.registros[0].valor, "A", ahora);
                if (a.empty()) throw std::runtime_error("delegación sin dirección");
                servidor = a[0].valor;
                if (minimiza_) pregunta = alarga(zona, nombre);
                continue;
            }
            if (pregunta != nombre) {  // no había corte de zona: se añade otra etiqueta
                pregunta = alarga(pregunta, nombre);
                continue;
            }
            for (const auto& x : r.registros)
                if (dentro(x.nombre, zona)) guarda(x, ahora);
            if (r.registros.empty()) {
                negativas_[nombre] = ahora + s.ttl_negativo;
                return {};
            }
            return resuelve(nombre, ahora, nivel + 1);
        }
        throw std::runtime_error("sin respuesta");
    }

private:
    static std::string alarga(const std::string& sufijo, const std::string& nombre) {
        const std::size_t sobra = nombre.size() - sufijo.size();
        if (sobra == 0) return nombre;
        const std::size_t desde = sufijo.empty() ? nombre.size() : sobra - 1;
        if (desde == 0) return nombre;
        const auto p = nombre.rfind('.', desde - 1);
        return p == std::string::npos ? nombre : nombre.substr(p + 1);
    }
    void guarda(const Registro& r, int ahora) { cache_[{r.nombre, r.tipo}][r.valor] = {r, ahora + r.ttl}; }
    std::vector<Registro> busca(const std::string& nombre, const std::string& tipo, int ahora) const {
        std::vector<Registro> v;
        if (const auto it = cache_.find({nombre, tipo}); it != cache_.end())
            for (const auto& [valor, par] : it->second)
                if (ahora < par.second) v.push_back(par.first);
        return v;
    }

    std::map<std::string, Autoritativo*> red_;
    bool minimiza_;
    std::map<std::pair<std::string, std::string>, std::map<std::string, std::pair<Registro, int>>> cache_;
    std::map<std::string, int> negativas_;
};

void prueba_dns() {
    Autoritativo raiz{"", {{"edu", "NS", "a3.nstld.com", 1000}, {"a3.nstld.com", "A", "192.5.6.32", 1000}}, 60, {}};
    Autoritativo edu{"edu", {{"princeton.edu", "NS", "dns.princeton.edu", 1000}, {"dns.princeton.edu", "A", "128.112.129.15", 1000}}, 60, {}};
    Autoritativo princeton{"princeton.edu",
                           {{"email.princeton.edu", "A", "128.112.198.35", 300},
                            {"cs.princeton.edu", "NS", "dns1.cs.princeton.edu", 1000},
                            {"dns1.cs.princeton.edu", "A", "128.112.136.10", 1000}},
                           60, {}};
    Autoritativo cs{"cs.princeton.edu",
                    {{"penguins.cs.princeton.edu", "A", "128.112.155.166", 300},
                     {"www.cs.princeton.edu", "CNAME", "coreweb.cs.princeton.edu", 60},
                     {"coreweb.cs.princeton.edu", "A", "128.112.136.35", 60}},
                    60, {}};
    const std::map<std::string, Autoritativo*> red{
        {"198.41.0.4", &raiz}, {"192.5.6.32", &edu}, {"128.112.129.15", &princeton}, {"128.112.136.10", &cs}};
    using V = std::vector<std::string>;

    // La raíz da la dirección de a3.nstld.com, que cae dentro de su zona: todo.
    Resolutor r(red, false);
    assert(r.resuelve("penguins.cs.princeton.edu", 0) == V{"128.112.155.166"} && r.consultas == 4);
    assert(r.resuelve("penguins.cs.princeton.edu", 299) == V{"128.112.155.166"} && r.consultas == 4);
    assert(r.resuelve("www.cs.princeton.edu", 299) == V{"128.112.136.35"} && r.consultas == 6);  // alias y dirección
    assert(r.resuelve("penguins.cs.princeton.edu", 300).size() == 1 && r.consultas == 7);         // caducó solo la hoja
    assert(r.resuelve("penguins.cs.princeton.edu", 1000).size() == 1 && r.consultas == 11);       // caducó todo

    // Respuesta negativa: aunque el nombre se cree después, sigue «sin existir» hasta que caduca.
    assert(r.resuelve("nuevo.cs.princeton.edu", 1001).empty());
    cs.registros.push_back({"nuevo.cs.princeton.edu", "A", "128.112.1.1", 300});
    assert(r.resuelve("nuevo.cs.princeton.edu", 1060).empty() && r.resuelve("nuevo.cs.princeton.edu", 1061).size() == 1);

    // Minimización: nadie salvo el último servidor conoce el nombre completo.
    for (Autoritativo* s : {&raiz, &edu, &princeton, &cs}) s->preguntas.clear();
    Resolutor m(red, true);
    assert(m.resuelve("penguins.cs.princeton.edu", 0) == V{"128.112.155.166"} && m.consultas == 4);
    assert(raiz.preguntas == V{"edu"} && edu.preguntas == V{"princeton.edu"} && princeton.preguntas == V{"cs.princeton.edu"});
    // Sin corte de zona hace falta una pregunta más.
    princeton.registros.push_back({"a.lab.princeton.edu", "A", "128.112.1.2", 300});
    const int antes = m.consultas;
    assert(m.resuelve("a.lab.princeton.edu", 1) == V{"128.112.1.2"} && m.consultas == antes + 2);

    // Envenenamiento por registros añadidos: el servidor de atacante.edu habla de princeton.edu.
    Autoritativo malo{"atacante.edu",
                      {{"x.atacante.edu", "NS", "email.princeton.edu", 9999}, {"email.princeton.edu", "A", "6.6.6.6", 9999}},
                      60, {}};
    edu.registros.push_back({"atacante.edu", "NS", "ns.atacante.edu", 1000});
    edu.registros.push_back({"ns.atacante.edu", "A", "6.6.6.1", 1000});
    auto red2 = red;
    red2["6.6.6.1"] = &malo;
    Resolutor v(red2, false);
    assert(falla([&] { v.resuelve("a.x.atacante.edu", 0); }));
    assert(v.resuelve("email.princeton.edu", 0) == V{"128.112.198.35"});
    std::cout << "Acertar el identificador DNS con 1000 respuestas falsas: " << std::setprecision(3) << 1000.0 / 65536 << "; con el puerto también al azar: "
              << 1000.0 / std::pow(2.0, 32) << '\n';
}

// ---------- MD5, solo para comprobar el ejemplo de claves de SNMPv3 ----------

std::string md5(std::string m) {
    static const std::array<int, 16> giros{7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21};
    std::array<std::uint32_t, 4> h{0x67452301U, 0xefcdab89U, 0x98badcfeU, 0x10325476U};
    const std::uint64_t bits = 8 * static_cast<std::uint64_t>(m.size());
    m += '\x80';
    while (m.size() % 64 != 56) m += '\0';
    for (unsigned i = 0; i < 8; ++i) m += static_cast<char>(bits >> (8 * i) & 255U);
    std::array<std::uint32_t, 64> k{};
    for (std::size_t i = 0; i < 64; ++i)
        k[i] = static_cast<std::uint32_t>(std::floor(std::abs(std::sin(static_cast<double>(i + 1))) * 4294967296.0));
    for (std::size_t b = 0; b < m.size(); b += 64) {
        std::array<std::uint32_t, 16> w{};
        for (std::size_t i = 0; i < 64; ++i) w[i / 4] |= static_cast<std::uint32_t>(static_cast<unsigned char>(m[b + i])) << (8 * (i % 4));
        auto [a, bb, c, d] = h;
        for (std::size_t i = 0; i < 64; ++i) {
            std::uint32_t f = 0;
            std::size_t g = 0;
            switch (i / 16) {
                case 0: f = (bb & c) | (~bb & d); g = i; break;
                case 1: f = (d & bb) | (~d & c); g = (5 * i + 1) % 16; break;
                case 2: f = bb ^ c ^ d; g = (3 * i + 5) % 16; break;
                default: f = c ^ (bb | ~d); g = 7 * i % 16; break;
            }
            const std::uint32_t t = d;
            d = c;
            c = bb;
            bb += std::rotl(a + f + k[i] + w[g], giros[i / 16 * 4 + i % 4]);
            a = t;
        }
        h[0] += a, h[1] += bb, h[2] += c, h[3] += d;
    }
    std::string r;
    for (const auto x : h)
        for (unsigned i = 0; i < 4; ++i) r += static_cast<char>(x >> (8 * i) & 255U);
    return r;
}

std::string hexadecimal(const std::string& s) {
    const std::string cifras = "0123456789abcdef";
    std::string r;
    for (const char c : s) {
        const auto b = static_cast<unsigned char>(c);
        r += cifras[b >> 4U];
        r += cifras[b & 15U];
    }
    return r;
}

std::string xor_de(std::string a, const std::string& b) {
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = static_cast<char>(a[i] ^ b.at(i));
    return a;
}

// ---------- SNMP ----------

using Oid = std::vector<std::uint32_t>;
using Par = std::pair<Oid, std::string>;

Oid operator+(Oid a, const Oid& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

bool prefijo(const Oid& p, const Oid& o) { return p.size() <= o.size() && std::equal(p.begin(), p.end(), o.begin()); }

class Agente {
public:
    std::map<Oid, std::string> valores;  // el orden de std::map es el lexicográfico
    std::set<Oid> escribibles;
    Oid cerrojo;  // objeto TestAndIncr
    int consultas = 0;

    std::optional<std::vector<Par>> get(const std::vector<Oid>& v) {
        ++consultas;
        std::vector<Par> r;
        for (const auto& o : v) {
            const auto it = valores.find(o);
            if (it == valores.end()) return std::nullopt;  // versión 1: todo o nada
            r.push_back(*it);
        }
        return r;
    }
    std::vector<Par> get_next(const std::vector<Oid>& v) {
        ++consultas;
        return siguientes(v);
    }
    std::vector<Par> get_bulk(std::vector<Oid> v, int repeticiones) {
        ++consultas;
        std::vector<Par> r;
        for (int i = 0; i < repeticiones; ++i) {
            const auto fila = siguientes(v);
            r.insert(r.end(), fila.begin(), fila.end());
            for (std::size_t j = 0; j < v.size(); ++j) v[j] = fila[j].first;
        }
        return r;
    }
    bool set(const std::vector<Par>& v) {
        ++consultas;
        for (const auto& [o, valor] : v)
            if (o == cerrojo ? valores.at(o) != valor : !escribibles.contains(o)) return false;
        for (const auto& [o, valor] : v) valores[o] = o == cerrojo ? std::to_string(std::stoi(valor) + 1) : valor;
        return true;
    }

private:
    std::vector<Par> siguientes(const std::vector<Oid>& v) const {
        std::vector<Par> r;
        for (const auto& o : v) {
            const auto it = valores.upper_bound(o);
            r.push_back(it == valores.end() ? Par{o, "endOfMibView"} : Par{*it});
        }
        return r;
    }
};

std::vector<Par> recorre(Agente& a, const Oid& raiz) {
    std::vector<Par> r;
    Oid o = raiz;
    while (true) {
        const Par p = a.get_next({o})[0];
        if (!prefijo(raiz, p.first) || p.first == o) return r;
        r.push_back(p);
        o = p.first;
    }
}

enum class Fila { no_existe, no_lista, inactiva, activa };
enum class Orden { crear_y_activar, crear_y_esperar, activar, destruir };

struct FilaSnmp {
    Fila estado = Fila::no_existe;
    std::map<std::string, std::string> columnas;
    std::string dueno;

    bool aplica(Orden o, const std::map<std::string, std::string>& nuevas, const std::string& quien) {
        const bool crea = o == Orden::crear_y_activar || o == Orden::crear_y_esperar;
        if (o == Orden::destruir) return *this = {}, true;
        if (crea != (estado == Fila::no_existe)) return false;  // crear exige que la fila no exista
        auto c = columnas;
        for (const auto& [k, v] : nuevas) c[k] = v;
        const bool completa = c.contains("destino") && c.contains("intervalo");
        if (o != Orden::crear_y_esperar && !completa) return false;
        columnas = c;
        if (crea) dueno = quien;
        estado = o == Orden::crear_y_esperar ? (completa ? Fila::inactiva : Fila::no_lista) : Fila::activa;
        return true;
    }
};

void prueba_snmp() {
    const Oid mib2{1, 3, 6, 1, 2, 1};
    const Oid nombre = mib2 + Oid{1, 5, 0}, tabla = mib2 + Oid{2, 2, 1};
    Agente a;
    for (std::uint32_t i = 1; i <= 7; ++i) a.valores[mib2 + Oid{1, i, 0}] = "sistema" + std::to_string(i);
    const std::vector<std::vector<std::string>> filas{{"1", "lo", "16436"}, {"2", "eth0", "1500"}, {"3", "eth1", "1500"}, {"4", "ppp0", "1420"}};
    for (std::uint32_t f = 1; f <= 4; ++f)
        for (std::uint32_t c = 1; c <= 3; ++c) a.valores[tabla + Oid{c, f}] = filas[f - 1][c - 1];
    a.valores[mib2 + Oid{3, 1, 0}] = "fuera";
    a.escribibles = {nombre};

    assert(a.get_next({mib2 + Oid{1}})[0].first == (mib2 + Oid{1, 1, 0}));
    assert(!a.get({mib2 + Oid{1, 5}}) && a.get({nombre}).value()[0].second == "sistema5");  // falta el .0 final
    const auto t = recorre(a, tabla);
    assert(t.size() == 12 && t[0].second == "1" && t[4].second == "lo" && t[8].second == "16436");  // por columnas
    assert(t[5].first == (tabla + Oid{2, 2}));

    // La misma tabla: valor a valor, por filas y en bloque.
    a.consultas = 0;
    recorre(a, tabla);
    const int uno = a.consultas;
    a.consultas = 0;
    std::vector<Oid> cursor{tabla + Oid{1}, tabla + Oid{2}, tabla + Oid{3}};
    std::vector<std::vector<std::string>> leidas;
    while (true) {
        const auto v = a.get_next(cursor);
        if (!prefijo(tabla + Oid{1}, v[0].first)) break;
        leidas.push_back({v[0].second, v[1].second, v[2].second});
        for (std::size_t j = 0; j < 3; ++j) cursor[j] = v[j].first;
    }
    const int por_filas = a.consultas;
    assert(leidas == filas);
    a.consultas = 0;
    const auto bloque = a.get_bulk({tabla + Oid{1}, tabla + Oid{2}, tabla + Oid{3}}, 5);
    assert(bloque.size() == 15 && bloque[11].second == "1420" && bloque[14].second == "fuera");
    assert(uno == 13 && por_filas == 5 && a.consultas == 1);
    std::cout << "Leer una tabla de 4 filas y 3 columnas: " << uno << " peticiones valor a valor, " << por_filas << " por filas, 1 en bloque\n";

    // Orden numérico, no de texto: la columna 10 va después de la 2.
    Agente n;
    n.valores[{1, 10}] = "diez";
    n.valores[{1, 2}] = "dos";
    assert(n.get_next({{1}})[0].second == "dos");

    // Set es atómico, y TestAndIncr evita que dos gestores se pisen.
    assert(!a.set({{nombre, "x"}, {tabla + Oid{2, 1}, "y"}}) && a.valores.at(nombre) == "sistema5");
    a.cerrojo = {1, 9, 0};
    a.valores[a.cerrojo] = "7";
    const std::string visto_a = a.valores.at(a.cerrojo), visto_b = a.valores.at(a.cerrojo);
    assert(a.set({{a.cerrojo, visto_a}, {nombre, "de A"}}));
    assert(!a.set({{a.cerrojo, visto_b}, {nombre, "de B"}}) && a.valores.at(nombre) == "de A");
    assert(a.set({{a.cerrojo, a.valores.at(a.cerrojo)}, {nombre, "de B"}}) && a.valores.at(a.cerrojo) == "9");

    FilaSnmp f;
    assert(!f.aplica(Orden::activar, {}, "A") && f.aplica(Orden::crear_y_esperar, {{"destino", "10.0.0.1"}}, "A"));
    assert(f.estado == Fila::no_lista && !f.aplica(Orden::activar, {}, "A"));
    assert(!f.aplica(Orden::crear_y_activar, {{"destino", "x"}, {"intervalo", "1"}}, "B") && f.dueno == "A");
    assert(f.aplica(Orden::activar, {{"intervalo", "60"}}, "A") && f.estado == Fila::activa);
    assert(f.aplica(Orden::destruir, {}, "A") && f.estado == Fila::no_existe);

    // Claves de SNMPv3: el ejemplo de Dordal con «saskatchewan».
    assert(hexadecimal(md5("")) == "d41d8cd98f00b204e9800998ecf8427e" && hexadecimal(md5("abc")) == "900150983cd24fb0d6963f7d28e17f72");
    std::string largo;
    while (largo.size() < (1U << 20U)) largo += "saskatchewan";
    largo.resize(1U << 20U);
    const std::string resumen = md5(largo), motor = "\x80" + std::string("\x00\x1f\x88\x80\x88\x9c\xb0\x38\xb1\xac\xa6\x50", 12);
    assert(hexadecimal(resumen) == "3da9dbfc3a78acb675e436746e1f4f8a");
    const std::string local = md5(resumen + motor + resumen);
    assert(hexadecimal(local) == "7293f49a82fc950f5c344efd94dbb7db");
    // Cambio de clave: viajan azar y delta; el agente recupera la nueva.
    const std::string azar = md5("azar"), nueva = md5("nueva"), delta = xor_de(md5(local + azar), nueva);
    assert(xor_de(md5(local + azar), delta) == nueva);

    // Contadores de 32 bits.
    const double vuelta = std::pow(2.0, 32) * 8 / 1e9;
    assert(std::abs(vuelta - 34.36) < 0.01 && 24 * 3600 * 100 == 0x83d600);
}

// ---------- Redes superpuestas ----------

using Matriz = std::vector<std::vector<double>>;

Matriz distancias(Matriz d) {
    const std::size_t n = d.size();
    for (std::size_t k = 0; k < n; ++k)
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j) d[i][j] = std::min(d[i][j], d[i][k] + d[k][j]);
    return d;
}

double utilidad(const Matriz& malla, const Matriz& internet, std::size_t i, std::size_t j) {
    const Matriz antes = distancias(malla);
    Matriz con = malla;
    con[i][j] = con[j][i] = internet[i][j];
    const Matriz despues = distancias(con);
    double u = 0;
    for (std::size_t m = 0; m < malla.size(); ++m)
        if (m != i && despues[i][m] < antes[i][m]) u += (antes[i][m] - despues[i][m]) / antes[i][m];
    return u;
}

void prueba_superpuestas() {
    // PD, figura de los cuatro equipos: A, B junto a R1; C, D junto a R2.
    // Copias por enlace físico: A-R1, B-R1, R1-R2, C-R2, D-R2.
    const auto copias = [](const std::vector<std::pair<int, int>>& tuneles) {
        std::array<int, 5> c{};
        for (const auto& [x, y] : tuneles) {
            const auto acceso = [](int h) { return static_cast<std::size_t>(h < 2 ? h : h + 1); };
            ++c[acceso(x)];
            ++c[acceso(y)];
            if ((x < 2) != (y < 2)) ++c[2];
        }
        return c;
    };
    assert((copias({{0, 1}, {0, 2}, {0, 3}}) == std::array<int, 5>{3, 1, 2, 1, 1}));  // envío directo a cada uno
    assert((copias({{0, 1}, {0, 2}, {2, 3}}) == std::array<int, 5>{2, 1, 1, 2, 1}));  // árbol entre equipos

    const double inf = std::numeric_limits<double>::infinity();
    const Matriz internet{{0, 10, 60, 60}, {10, 0, 60, 60}, {60, 60, 0, 10}, {60, 60, 10, 0}};
    Matriz malla(4, std::vector<double>(4, inf));  // la cadena A-C-B-D cruza tres veces el enlace largo
    for (std::size_t i = 0; i < 4; ++i) malla[i][i] = 0;
    for (const auto& [x, y] : std::vector<std::pair<std::size_t, std::size_t>>{{0, 2}, {2, 1}, {1, 3}}) malla[x][y] = malla[y][x] = internet[x][y];
    assert(distancias(malla)[0][1] == 120 && distancias(malla)[0][3] == 180);
    const double u = utilidad(malla, internet, 0, 1);  // A-B: 120 a 10, y A-D: 180 a 70
    assert(std::abs(u - (110.0 / 120 + 110.0 / 180)) < 1e-12);
    std::cout << "Utilidad de añadir A-B a la malla: " << u << '\n';

    // RON: si la ruta directa cae, un solo intermedio suele bastar.
    std::mt19937 g(3);
    std::bernoulli_distribution cae(0.1);
    int caidas = 0, salvadas = 0;
    for (int ensayo = 0; ensayo < 20000; ++ensayo) {
        std::array<std::array<bool, 12>, 12> viva{};
        for (std::size_t i = 0; i < 12; ++i)
            for (std::size_t j = 0; j < i; ++j) viva[i][j] = viva[j][i] = !cae(g);
        if (viva[0][1]) continue;
        ++caidas;
        bool hay = false;
        for (std::size_t k = 2; k < 12; ++k) hay = hay || (viva[0][k] && viva[k][1]);
        salvadas += hay ? 1 : 0;
    }
    assert(salvadas >= caidas - 1);  // fallos independientes: (1-0,81)^10 es 6e-8
}

// ---------- Inundación al estilo de Gnutella ----------

struct Busqueda {
    int mensajes = 0, saltos = -1;
};

Busqueda inunda(const std::vector<std::vector<int>>& vecinos, int origen, int dueno, int ttl) {
    std::vector<int> previo(vecinos.size(), -1), salto(vecinos.size(), 0);
    std::queue<int> cola;
    cola.push(origen);
    previo[static_cast<std::size_t>(origen)] = origen;
    Busqueda b;
    while (!cola.empty()) {
        const int n = cola.front();
        cola.pop();
        const auto un = static_cast<std::size_t>(n);
        if (n == dueno) {  // la respuesta vuelve por el camino que cada nodo recuerda
            b.saltos = 0;
            for (int x = n; x != origen; x = previo[static_cast<std::size_t>(x)]) ++b.saltos;
            continue;
        }
        if (salto[un] == ttl) continue;
        for (const int v : vecinos[un]) {
            if (v == previo[un]) continue;
            ++b.mensajes;
            const auto uv = static_cast<std::size_t>(v);
            if (previo[uv] >= 0) continue;  // identificador ya visto
            previo[uv] = n;
            salto[uv] = salto[un] + 1;
            cola.push(v);
        }
    }
    return b;
}

void prueba_inundacion() {
    const int n = 2000;
    std::mt19937 g(5);
    std::uniform_int_distribution<int> nodo(0, n - 1);
    std::vector<std::vector<int>> v(n);
    const auto une = [&](int a, int b) {
        v[static_cast<std::size_t>(a)].push_back(b);
        v[static_cast<std::size_t>(b)].push_back(a);
    };
    for (int i = 1; i < n; ++i) une(i, std::uniform_int_distribution<int>(0, i - 1)(g));
    for (int i = 0; i < 2 * n; ++i)
        if (const int a = nodo(g), b = nodo(g); a != b) une(a, b);
    double mensajes = 0;
    int hallados_corto = 0, hallados = 0;
    for (int k = 0; k < 200; ++k) {
        const int a = nodo(g), b = nodo(g);
        const auto larga = inunda(v, a, b, 50), corta = inunda(v, a, b, 3);
        hallados += larga.saltos >= 0 ? 1 : 0;
        hallados_corto += corta.saltos >= 0 ? 1 : 0;
        assert(corta.saltos < 0 || corta.saltos == larga.saltos);
        mensajes += larga.mensajes;
    }
    assert(hallados == 200 && hallados_corto < 200);
    std::cout << "Inundación en " << n << " nodos: " << std::lround(mensajes / 200) << " mensajes por búsqueda; con TTL 3 encuentra "
              << hallados_corto / 2.0 << " %\n";
}

// ---------- Dispersión consistente y CARP ----------

std::uint64_t mezcla(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ x >> 30U) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ x >> 27U) * 0x94d049bb133111ebULL;
    return x ^ x >> 31U;
}

std::uint64_t separacion(std::uint64_t a, std::uint64_t b) { return std::min(a - b, b - a); }  // sobre el círculo

class Circulo {
public:
    void pon(int servidor, int puntos = 1) {
        for (int i = 0; i < puntos; ++i) puntos_[mezcla(static_cast<std::uint64_t>(servidor) * 1000 + static_cast<std::uint64_t>(i) + 1)] = servidor;
    }
    void quita(int servidor) {
        std::erase_if(puntos_, [&](const auto& p) { return p.second == servidor; });
    }
    int de(std::uint64_t clave) const {
        auto s = puntos_.lower_bound(clave);
        auto a = s == puntos_.begin() ? std::prev(puntos_.end()) : std::prev(s);
        if (s == puntos_.end()) s = puntos_.begin();
        return separacion(clave, a->first) <= separacion(clave, s->first) ? a->second : s->second;
    }

private:
    std::map<std::uint64_t, int> puntos_;
};

int carp(std::uint64_t url, const std::vector<int>& servidores, const std::vector<int>& carga, int umbral) {
    std::vector<std::pair<std::uint64_t, int>> v;
    for (const int s : servidores) v.emplace_back(mezcla(url ^ mezcla(static_cast<std::uint64_t>(s) + 777)), s);
    std::sort(v.rbegin(), v.rend());
    for (const auto& [p, s] : v)
        if (carga[static_cast<std::size_t>(s)] < umbral) return s;
    return v[0].second;
}

void prueba_dispersion() {
    const int servidores = 100, claves = 100000;
    Circulo uno, muchos;
    for (int s = 0; s < servidores; ++s) uno.pon(s), muchos.pon(s, 100);
    std::vector<int> antes, todos, carga(servidores), carga_muchos(servidores), libre(servidores);
    for (int s = 0; s < servidores; ++s) todos.push_back(s);
    std::vector<int> antes_carp;
    const int sin_limite = std::numeric_limits<int>::max();
    for (int k = 0; k < claves; ++k) {
        const auto x = mezcla(static_cast<std::uint64_t>(k) + (1ULL << 40U));
        antes.push_back(uno.de(x));
        antes_carp.push_back(carp(x, todos, libre, sin_limite));
        ++carga[static_cast<std::size_t>(antes.back())];
        ++carga_muchos[static_cast<std::size_t>(muchos.de(x))];
    }
    const auto maximo = [](const std::vector<int>& v) { return *std::max_element(v.begin(), v.end()) / 1000.0; };
    assert(maximo(carga) > 2 && maximo(carga_muchos) < 1.5);

    const int cae = static_cast<int>(std::max_element(carga.begin(), carga.end()) - carga.begin());
    uno.quita(cae);
    std::vector<int> quedan = todos;
    std::erase(quedan, cae);
    std::set<int> herederos, herederos_carp;
    int movidas_modulo = 0;
    for (int k = 0; k < claves; ++k) {
        const auto x = mezcla(static_cast<std::uint64_t>(k) + (1ULL << 40U));
        const auto uk = static_cast<std::size_t>(k);
        movidas_modulo += x % 100 != x % 99 ? 1 : 0;
        if (const int s = uno.de(x); s != antes[uk]) {
            assert(antes[uk] == cae);  // solo se mueve lo del que cae
            herederos.insert(s);
        }
        if (const int s = carp(x, quedan, libre, sin_limite); s != antes_carp[uk]) {
            assert(antes_carp[uk] == cae);
            herederos_carp.insert(s);
        }
    }
    assert(herederos.size() == 2 && herederos_carp.size() == 99 && movidas_modulo > 98 * claves / 100);
    std::cout << "Cae 1 de 100 servidores: con módulo se mueve el " << 100.0 * movidas_modulo / claves
              << " % de las claves; en el círculo, solo las suyas, a " << herederos.size() << " vecinos; con CARP, a " << herederos_carp.size() << '\n';
    std::cout << "Carga máxima respecto a la media: " << maximo(carga) << " con un punto por servidor, " << maximo(carga_muchos) << " con 100\n";

    // Una página muy popular: por debajo del umbral va a uno; al crecer la carga se reparte.
    std::vector<int> c(10);
    std::set<int> usados;
    const std::vector<int> diez{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    for (int i = 0; i < 95; ++i) {
        const int s = carp(42, diez, c, 10);
        ++c[static_cast<std::size_t>(s)];
        usados.insert(s);
        assert(usados.size() == static_cast<std::size_t>(i / 10 + 1));
    }
}

// ---------- Pastry ----------

constexpr unsigned cifras_id = 8;  // identificadores de 32 bits, en hexadecimal

unsigned cifra(std::uint32_t x, unsigned i) { return x >> (4 * (cifras_id - 1 - i)) & 15U; }
unsigned comunes(std::uint32_t a, std::uint32_t b) { return a == b ? cifras_id : static_cast<unsigned>(std::countl_zero(a ^ b)) / 4; }
std::uint32_t lejos(std::uint32_t a, std::uint32_t b) { return std::min(a - b, b - a); }

class Pastry {
public:
    Pastry(std::size_t n, std::mt19937& g) {
        std::set<std::uint32_t> s;
        std::uniform_int_distribution<std::uint32_t> id;
        while (s.size() < n) s.insert(id(g));
        ids.assign(s.begin(), s.end());
        tablas_.resize(n);
        for (std::size_t i = 0; i < n; ++i)
            for (int k = 0; k < 4 * static_cast<int>(std::log2(n)) * 16; ++k) aprende(i, std::uniform_int_distribution<std::size_t>(0, n - 1)(g));
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j) aprende(i, j);  // completa los huecos
    }

    std::size_t duenio(std::uint32_t objeto) const {
        std::size_t m = 0;
        for (std::size_t i = 1; i < ids.size(); ++i)
            if (lejos(ids[i], objeto) < lejos(ids[m], objeto)) m = i;
        return m;
    }

    int ruta(std::size_t nodo, std::uint32_t objeto, bool con_hojas) const {
        const std::size_t n = ids.size();
        for (int saltos = 0; saltos < 100; ++saltos) {
            std::size_t mejor = nodo;
            bool abarca = false;
            if (con_hojas) {  // cuatro vecinos por cada lado
                const std::uint32_t desde = ids[(nodo + n - 4) % n], hasta = ids[(nodo + 4) % n];
                abarca = objeto - desde <= hasta - desde;
                for (std::size_t k = 0; k <= 8; ++k)
                    if (const std::size_t v = (nodo + n - 4 + k) % n; lejos(ids[v], objeto) < lejos(ids[mejor], objeto)) mejor = v;
            }
            if (abarca) return mejor == duenio(objeto) ? saltos + (mejor != nodo ? 1 : 0) : -1;
            const unsigned l = comunes(ids[nodo], objeto);
            std::size_t sig = nodo;
            if (const auto it = tablas_[nodo].find({l, l < cifras_id ? cifra(objeto, l) : 0U}); it != tablas_[nodo].end())
                sig = it->second;
            else {  // otro conocido con prefijo no más corto y más cercano
                for (const auto& [clave, v] : tablas_[nodo])
                    if (comunes(ids[v], objeto) >= l && lejos(ids[v], objeto) < lejos(ids[sig], objeto)) sig = v;
                if (con_hojas && sig == nodo) sig = mejor;
            }
            if (sig == nodo) return nodo == duenio(objeto) ? saltos : -1;
            nodo = sig;
        }
        return -1;
    }

    std::size_t tamano_medio() const {
        std::size_t t = 0;
        for (const auto& x : tablas_) t += x.size();
        return t / tablas_.size();
    }

    std::vector<std::uint32_t> ids;

private:
    void aprende(std::size_t i, std::size_t j) {
        if (i == j) return;
        const unsigned l = comunes(ids[i], ids[j]);
        tablas_[i].try_emplace({l, cifra(ids[j], l)}, j);
    }
    std::vector<std::map<std::pair<unsigned, unsigned>, std::size_t>> tablas_;
};

void prueba_pastry() {
    assert(comunes(0x65a1fc00U, 0xd46a1c00U) == 0 && comunes(0xd4213f00U, 0xd46a1c00U) == 2 && cifra(0xd46a1c00U, 2) == 6);
    std::mt19937 g(7);
    const std::size_t n = 2000;
    const Pastry p(n, g);
    std::uniform_int_distribution<std::uint32_t> id;
    std::uniform_int_distribution<std::size_t> nodo(0, n - 1);
    double saltos = 0;
    int peor = 0, sin_hojas = 0;
    const int busquedas = 2000;
    for (int k = 0; k < busquedas; ++k) {
        const auto o = id(g);
        const auto desde = nodo(g);
        const int s = p.ruta(desde, o, true);
        assert(s >= 0);  // siempre llega al más cercano
        saltos += s;
        peor = std::max(peor, s);
        sin_hojas += p.ruta(desde, o, false) < 0 ? 1 : 0;
    }
    const double cota = std::log(static_cast<double>(n)) / std::log(16.0);
    assert(saltos / busquedas < cota + 0.5 && sin_hojas > 0);
    std::cout << "Pastry con " << n << " nodos: " << saltos / busquedas << " saltos de media (log16 N = " << cota << "), " << peor
              << " como máximo, tabla de " << p.tamano_medio() << " entradas; sin vecinos próximos falla el "
              << 100.0 * sin_hojas / busquedas << " %\n";
}

// ---------- Enjambre ----------

// Cada equipo sube una pieza y baja a lo sumo una por turno. Devuelve los turnos.
int enjambre(std::size_t equipos, std::size_t piezas, bool al_azar, std::mt19937& g) {
    std::vector<std::vector<char>> tiene(equipos + 1, std::vector<char>(piezas, 0));
    tiene[0].assign(piezas, 1);
    std::size_t faltan = equipos * piezas;
    int turnos = 0;
    while (faltan > 0) {
        ++turnos;
        const auto antes = tiene;
        std::vector<char> ocupado(equipos + 1, 0);
        std::vector<std::size_t> orden(equipos + 1);
        for (std::size_t i = 0; i <= equipos; ++i) orden[i] = i;
        std::shuffle(orden.begin(), orden.end(), g);
        for (const std::size_t quien : orden) {
            if (ocupado[quien] != 0) continue;
            std::vector<std::pair<std::size_t, std::size_t>> opciones;  // (emisor, pieza)
            std::vector<std::size_t> emisores;
            for (std::size_t e = 0; e <= equipos; ++e) emisores.push_back(e);
            std::shuffle(emisores.begin(), emisores.end(), g);
            for (const std::size_t e : emisores) {
                if (ocupado[e] != 0 || e == quien) continue;
                for (std::size_t p = 0; p < piezas; ++p)
                    if (antes[e][p] != 0 && tiene[quien][p] == 0) {
                        opciones.emplace_back(e, p);
                        if (!al_azar) break;  // en orden: la primera que falta
                    }
                if (!opciones.empty()) break;
            }
            if (opciones.empty()) continue;
            const auto [e, p] = opciones[std::uniform_int_distribution<std::size_t>(0, opciones.size() - 1)(g)];
            ocupado[e] = 1;
            tiene[quien][p] = 1;
            --faltan;
        }
    }
    return turnos;
}

void prueba_enjambre() {
    std::mt19937 g(11);
    const std::size_t equipos = 60, piezas = 60;
    const int azar = enjambre(equipos, piezas, true, g), orden = enjambre(equipos, piezas, false, g);
    const int servidor = static_cast<int>(equipos * piezas);
    assert(azar < orden && orden < servidor && azar >= static_cast<int>(piezas));
    std::cout << "60 equipos, 60 piezas: " << servidor << " turnos con un solo servidor, " << azar << " en enjambre al azar, " << orden << " en orden\n";
}

// ---------- Control de admisión ----------

void prueba_admision() {
    struct Enlace {
        int libre;
        bool admite(int kbps) { return kbps <= libre ? (libre -= kbps, true) : false; }
    };
    Enlace casa{100}, oficina{192};
    assert(casa.admite(64) && !casa.admite(64));  // la segunda llamada oye la señal de ocupado
    for (int i = 0; i < 3; ++i) assert(oficina.admite(64));
    assert(!oficina.admite(64));
}

int main() {
    std::cout << std::fixed << std::setprecision(3);
    prueba_correo();
    prueba_http();
    prueba_dns();
    prueba_snmp();
    prueba_superpuestas();
    prueba_inundacion();
    prueba_dispersion();
    prueba_pastry();
    prueba_enjambre();
    prueba_admision();
    std::cout << "Capítulo 12: todas las comprobaciones superadas\n";
}
