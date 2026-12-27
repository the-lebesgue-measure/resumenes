// Capítulo 10: formato y compresión de los datos.
// XDR, BER, NDR, Protocol Buffers y XML con esquema; RLE, DPCM, delta y
// diccionario; JPEG en miniatura; vídeo con cuadros I, P y B; difusión adaptable.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <numbers>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Bytes = std::vector<std::uint8_t>;

void agrega(Bytes& a, const Bytes& b) { a.insert(a.end(), b.begin(), b.end()); }

Bytes de_texto(const std::string& s) {
    Bytes r;
    for (const char c : s) r.push_back(static_cast<std::uint8_t>(c));
    return r;
}

// Lector que rechaza los mensajes truncados: los datos vienen de fuera.
class Lector {
public:
    explicit Lector(Bytes b) : datos_(std::move(b)) {}
    std::uint8_t byte() {
        if (pos_ >= datos_.size()) throw std::runtime_error("mensaje truncado");
        return datos_[pos_++];
    }
    Bytes trozo(std::size_t n) {
        if (n > datos_.size() - pos_) throw std::runtime_error("longitud imposible");
        Bytes r;
        for (std::size_t i = 0; i < n; ++i) r.push_back(datos_[pos_++]);
        return r;
    }
    bool fin() const { return pos_ == datos_.size(); }

private:
    Bytes datos_;
    std::size_t pos_ = 0;
};

std::string a_texto(const Bytes& b) { return {b.begin(), b.end()}; }

template <class F>
bool falla(F f) {
    try {
        f();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// La estructura del ejemplo de Peterson y Davie.
struct Item {
    std::int32_t cuenta = 0;
    std::string nombre;
    std::vector<std::int32_t> lista;
    bool operator==(const Item&) const = default;
};

const Item ejemplo{3, "JOHNSON", {497, 8321, 265}};

// ---------- XDR: forma canónica, sin etiquetas, múltiplos de 4 bytes ----------

namespace xdr {
void entero(Bytes& s, std::uint32_t v) {
    for (int d = 24; d >= 0; d -= 8) s.push_back(static_cast<std::uint8_t>(v >> d));
}
std::uint32_t lee_entero(Lector& l) {
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v = v << 8 | l.byte();
    return v;
}
void texto(Bytes& s, const std::string& t) {
    entero(s, static_cast<std::uint32_t>(t.size()));
    agrega(s, de_texto(t));
    while (s.size() % 4 != 0) s.push_back(0);
}
std::string lee_texto(Lector& l, std::size_t maximo) {
    const std::size_t n = lee_entero(l);
    if (n > maximo) throw std::runtime_error("texto demasiado largo");
    std::string t = a_texto(l.trozo(n));
    l.trozo((4 - n % 4) % 4);
    return t;
}
Bytes codifica(const Item& x) {
    Bytes s;
    entero(s, static_cast<std::uint32_t>(x.cuenta));
    texto(s, x.nombre);
    entero(s, static_cast<std::uint32_t>(x.lista.size()));
    for (const std::int32_t v : x.lista) entero(s, static_cast<std::uint32_t>(v));
    return s;
}
Item descodifica(const Bytes& b) {
    Lector l(b);
    Item x;
    x.cuenta = static_cast<std::int32_t>(lee_entero(l));
    x.nombre = lee_texto(l, 256);
    const std::uint32_t n = lee_entero(l);
    if (n > 100) throw std::runtime_error("lista demasiado larga");
    for (std::uint32_t i = 0; i < n; ++i) x.lista.push_back(static_cast<std::int32_t>(lee_entero(l)));
    return x;
}

// Lista enlazada: cada puntero es un booleano seguido, si procede, del nodo.
struct Nodo {
    std::int32_t valor;
    const Nodo* sig;
};
Bytes aplana(const Nodo* n) {
    Bytes s;
    for (; n != nullptr; n = n->sig) {
        entero(s, 1);
        entero(s, static_cast<std::uint32_t>(n->valor));
    }
    entero(s, 0);
    return s;
}
}  // namespace xdr

// ---------- ASN.1 BER: ternas (etiqueta, longitud, valor) ----------

namespace ber {
Bytes longitud(std::size_t n) {
    if (n <= 127) return {static_cast<std::uint8_t>(n)};
    Bytes b;
    for (; n > 0; n >>= 8) b.insert(b.begin(), static_cast<std::uint8_t>(n));
    b.insert(b.begin(), static_cast<std::uint8_t>(0x80 | b.size()));
    return b;
}
Bytes terna(std::uint8_t etiqueta, const Bytes& valor) {
    Bytes s{etiqueta};
    agrega(s, longitud(valor.size()));
    agrega(s, valor);
    return s;
}
// Complemento a dos con el menor número de bytes.
Bytes entero(std::int64_t v) {
    Bytes b;
    bool sigue = true;
    while (sigue) {
        b.insert(b.begin(), static_cast<std::uint8_t>(v & 0xff));
        const bool negativo = (v & 0x80) != 0;
        v >>= 8;
        sigue = !((v == 0 && !negativo) || (v == -1 && negativo));
    }
    return terna(0x02, b);
}
Bytes texto(const std::string& t) { return terna(0x04, de_texto(t)); }
Bytes oid(const std::vector<std::uint32_t>& niveles) {
    Bytes b{static_cast<std::uint8_t>(40 * niveles.at(0) + niveles.at(1))};
    for (std::size_t i = 2; i < niveles.size(); ++i) {
        std::uint32_t v = niveles[i];
        Bytes grupo{static_cast<std::uint8_t>(v & 0x7f)};
        while ((v >>= 7) != 0) grupo.insert(grupo.begin(), static_cast<std::uint8_t>(0x80 | (v & 0x7f)));
        agrega(b, grupo);
    }
    return terna(0x06, b);
}
Bytes secuencia(const std::vector<Bytes>& partes) {
    Bytes b;
    for (const Bytes& p : partes) agrega(b, p);
    return terna(0x30, b);
}
Bytes codifica(const Item& x) {
    std::vector<Bytes> l;
    for (const std::int32_t v : x.lista) l.push_back(entero(v));
    return secuencia({entero(x.cuenta), texto(x.nombre), secuencia(l)});
}
// Describe un mensaje sin conocer su definición: basta con las etiquetas.
std::string describe(const Bytes& b) {
    Lector l(b);
    std::string r;
    while (!l.fin()) {
        const std::uint8_t e = l.byte();
        std::size_t n = l.byte();
        if (n > 127) {
            const std::size_t k = n & 0x7f;
            if (k == 0 || k > 8) throw std::runtime_error("longitud no admitida");
            n = 0;
            for (std::size_t i = 0; i < k; ++i) n = n << 8 | l.byte();
        }
        const Bytes v = l.trozo(n);
        if (!r.empty()) r += ' ';
        if (e == 0x30) {
            r += '{' + describe(v) + '}';
        } else if (e == 0x02) {
            if (v.empty() || v.size() > 8) throw std::runtime_error("entero no admitido");
            std::uint64_t x = (v[0] & 0x80) != 0 ? ~std::uint64_t{0} : 0;
            for (const std::uint8_t c : v) x = x << 8 | c;
            r += std::to_string(static_cast<std::int64_t>(x));
        } else if (e == 0x04) {
            r += '"' + a_texto(v) + '"';
        } else {
            r += "?";
        }
    }
    return r;
}
}  // namespace ber

// ---------- NDR: el receptor lo arregla ----------

namespace ndr {
// Solo el caso de enteros: etiqueta de arquitectura de 4 bytes y formato propio.
Bytes codifica(const std::vector<std::uint32_t>& v, std::endian orden) {
    Bytes s{static_cast<std::uint8_t>(orden == std::endian::little ? 0x10 : 0x00), 0, 0, 0};
    for (const std::uint32_t x : v)
        for (int i = 0; i < 4; ++i) {
            const int d = orden == std::endian::little ? 8 * i : 24 - 8 * i;
            s.push_back(static_cast<std::uint8_t>(x >> d));
        }
    return s;
}
// Devuelve además si hubo que convertir.
std::pair<std::vector<std::uint32_t>, bool> descodifica(const Bytes& b, std::endian propio) {
    Lector l(b);
    const std::endian orden = l.trozo(4)[0] >> 4 == 1 ? std::endian::little : std::endian::big;
    std::vector<std::uint32_t> v;
    while (!l.fin()) {
        const Bytes c = l.trozo(4);
        std::uint32_t x = 0;
        for (std::size_t i = 0; i < 4; ++i) x = x << 8 | c[orden == std::endian::little ? 3 - i : i];
        v.push_back(x);
    }
    return {v, orden != propio};
}
}  // namespace ndr

// ---------- Protocol Buffers ----------

namespace pb {
void varint(Bytes& s, std::uint64_t v) {
    while (v > 127) {
        s.push_back(static_cast<std::uint8_t>(0x80 | (v & 0x7f)));
        v >>= 7;
    }
    s.push_back(static_cast<std::uint8_t>(v));
}
std::uint64_t lee_varint(Lector& l) {
    std::uint64_t v = 0;
    for (int d = 0; d < 70; d += 7) {
        const std::uint8_t b = l.byte();
        v |= static_cast<std::uint64_t>(b & 0x7f) << d;
        if ((b & 0x80) == 0) return v;
    }
    throw std::runtime_error("varint demasiado largo");
}
std::uint64_t zigzag(std::int64_t n) {
    return (static_cast<std::uint64_t>(n) << 1) ^ static_cast<std::uint64_t>(n >> 63);
}
void clave(Bytes& s, std::uint64_t campo, std::uint64_t tipo) { varint(s, campo << 3 | tipo); }
void campo_entero(Bytes& s, std::uint64_t campo, std::int64_t v) {
    clave(s, campo, 0);
    varint(s, static_cast<std::uint64_t>(v));
}
void campo_bytes(Bytes& s, std::uint64_t campo, const Bytes& b) {
    clave(s, campo, 2);
    varint(s, b.size());
    agrega(s, b);
}
Bytes codifica(const Item& x) {
    Bytes s, l;
    campo_entero(s, 1, x.cuenta);
    campo_bytes(s, 2, de_texto(x.nombre));
    for (const std::int32_t v : x.lista) varint(l, static_cast<std::uint64_t>(std::int64_t{v}));
    campo_bytes(s, 3, l);
    return s;
}
// Un lector antiguo se salta los campos que no conoce gracias al tipo.
Item descodifica(const Bytes& b, std::size_t* ignorados = nullptr) {
    Lector l(b);
    Item x;
    while (!l.fin()) {
        const std::uint64_t c = lee_varint(l);
        const std::uint64_t campo = c >> 3, tipo = c & 7;
        std::uint64_t entero = 0;
        Bytes trozo;
        if (tipo == 0) entero = lee_varint(l);
        else if (tipo == 1) trozo = l.trozo(8);
        else if (tipo == 2) trozo = l.trozo(lee_varint(l));
        else if (tipo == 5) trozo = l.trozo(4);
        else throw std::runtime_error("tipo no admitido");
        if (campo == 1 && tipo == 0) {
            x.cuenta = static_cast<std::int32_t>(entero);
        } else if (campo == 2 && tipo == 2) {
            x.nombre = a_texto(trozo);
        } else if (campo == 3 && tipo == 2) {
            Lector m(trozo);
            while (!m.fin()) x.lista.push_back(static_cast<std::int32_t>(lee_varint(m)));
        } else if (ignorados != nullptr) {
            ++*ignorados;
        }
    }
    return x;
}
}  // namespace pb

// ---------- XML con un esquema mínimo ----------

namespace xml {
struct Elemento {
    std::string nombre;
    std::string texto{};
    std::vector<Elemento> hijos{};
};
class Analizador {
public:
    explicit Analizador(std::string s) : s_(std::move(s)) {}
    Elemento documento() {
        blancos();
        if (s_.compare(i_, 5, "<?xml") == 0) i_ = busca("?>") + 2;
        blancos();
        Elemento e = elemento();
        blancos();
        if (i_ != s_.size()) throw std::runtime_error("sobra texto");
        return e;
    }

private:
    std::string s_;
    std::size_t i_ = 0;
    std::size_t busca(const std::string& t) const {
        const std::size_t p = s_.find(t, i_);
        if (p == std::string::npos) throw std::runtime_error("falta " + t);
        return p;
    }
    void blancos() {
        while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\n')) ++i_;
    }
    void espera(const std::string& t) {
        if (s_.compare(i_, t.size(), t) != 0) throw std::runtime_error("se esperaba " + t);
        i_ += t.size();
    }
    Elemento elemento() {
        espera("<");
        const std::size_t f = busca(">");
        Elemento e{.nombre = s_.substr(i_, f - i_)};
        i_ = f + 1;
        const std::size_t inicio = i_;
        blancos();
        while (s_.compare(i_, 1, "<") == 0 && s_.compare(i_, 2, "</") != 0) {
            e.hijos.push_back(elemento());
            blancos();
        }
        if (e.hijos.empty()) {
            i_ = busca("</");
            e.texto = s_.substr(inicio, i_ - inicio);
        }
        espera("</" + e.nombre + ">");
        return e;
    }
};
enum class Tipo { texto, entero, secuencia };
struct Regla {
    std::string nombre;
    Tipo tipo;
    std::vector<Regla> hijos{};
};
bool es_entero(const std::string& t) {
    const std::size_t signo = !t.empty() && (t[0] == '-' || t[0] == '+') ? 1 : 0;
    return t.size() > signo && t.find_first_not_of("0123456789", signo) == std::string::npos;
}
bool valida(const Elemento& e, const Regla& r) {
    if (e.nombre != r.nombre) return false;
    if (r.tipo != Tipo::secuencia) return e.hijos.empty() && (r.tipo == Tipo::texto || es_entero(e.texto));
    if (e.hijos.size() != r.hijos.size()) return false;
    for (std::size_t i = 0; i < e.hijos.size(); ++i)
        if (!valida(e.hijos[i], r.hijos[i])) return false;
    return true;
}
std::string codifica(const Item& x) {
    std::string s = "<item><count>" + std::to_string(x.cuenta) + "</count><name>" + x.nombre + "</name><list>";
    for (const std::int32_t v : x.lista) s += "<v>" + std::to_string(v) + "</v>";
    return s + "</list></item>";
}
}  // namespace xml

void prueba_formatos() {
    // Orden de los bytes: 34 677 374 = 02 11 22 7E.
    Bytes e;
    xdr::entero(e, 34677374);
    assert((e == Bytes{2, 17, 34, 126}));

    const Bytes x = xdr::codifica(ejemplo), b = ber::codifica(ejemplo), p = pb::codifica(ejemplo);
    const std::string m = xml::codifica(ejemplo);
    assert(xdr::descodifica(x) == ejemplo && pb::descodifica(p) == ejemplo);
    assert(x.size() == 32 && b.size() == 28 && p.size() == 19);
    assert(ber::describe(b) == "{3 \"JOHNSON\" {497 8321 265}}");
    std::cout << "Tamaño del mismo dato: XDR " << x.size() << ", BER " << b.size() << ", Protobuf " << p.size() << ", XML "
              << m.size() << " bytes\n";
    // Con enteros grandes la ventaja de los formatos variables desaparece.
    const Item grande{2000000000, "JOHNSON", {2000000000, 2000000001, 2000000002}};
    assert(xdr::codifica(grande).size() == 32 && ber::codifica(grande).size() == 37);
    assert(pb::codifica(grande).size() == 32);

    // Todo prefijo truncado se rechaza.
    for (std::size_t n = 0; n < x.size(); ++n)
        assert(falla([&] { xdr::descodifica(Bytes(x.begin(), x.begin() + static_cast<std::ptrdiff_t>(n))); }));

    const xdr::Nodo c{30, nullptr}, d{20, &c}, a{10, &d};
    assert((xdr::aplana(&a) == Bytes{0, 0, 0, 1, 0, 0, 0, 10, 0, 0, 0, 1, 0, 0, 0, 20, 0, 0, 0, 1, 0, 0, 0, 30, 0, 0, 0, 0}));
}

void prueba_ber() {
    assert((ber::entero(127) == Bytes{2, 1, 0x7f}));
    assert((ber::entero(128) == Bytes{2, 2, 0, 0x80}));
    assert((ber::entero(-128) == Bytes{2, 1, 0x80}));
    assert((ber::entero(10000000) == Bytes{2, 4, 0, 0x98, 0x96, 0x80}));
    assert((ber::oid({1, 3, 6, 1, 2, 1, 128, 9}) == Bytes{6, 8, 0x2b, 6, 1, 2, 1, 0x81, 0, 9}));
    assert((ber::longitud(38) == Bytes{38} && ber::longitud(201) == Bytes{0x81, 201} && ber::longitud(300) == Bytes{0x82, 1, 44}));
    // VarBindList de Dordal: 24 h son 8 640 000 centésimas (0x83d600), no 8 650 000.
    const Bytes v = ber::secuencia({ber::secuencia({ber::oid({1, 3, 6, 1, 2, 1, 1, 3, 0}), ber::entero(24 * 3600 * 100)})});
    assert((v == Bytes{0x30, 0x12, 0x30, 0x10, 6, 8, 0x2b, 6, 1, 2, 1, 1, 3, 0, 2, 4, 0, 0x83, 0xd6, 0}));
    for (std::int64_t n = -70000; n <= 70000; n += 7) assert(ber::describe(ber::entero(n)) == std::to_string(n));
}

void prueba_ndr() {
    const std::vector<std::uint32_t> v{1, 34677374};
    for (const std::endian emisor : {std::endian::little, std::endian::big})
        for (const std::endian receptor : {std::endian::little, std::endian::big}) {
            const auto [w, convertido] = ndr::descodifica(ndr::codifica(v, emisor), receptor);
            assert(w == v && convertido == (emisor != receptor));
        }
}

void prueba_protobuf() {
    const auto cod = [](std::uint64_t v) {
        Bytes s;
        pb::varint(s, v);
        return s;
    };
    assert((cod(2) == Bytes{2} && cod(127).size() == 1 && cod(128).size() == 2));
    assert((cod(365) == Bytes{0b11101101, 0b00000010}));
    // Un entero negativo corriente ocupa 10 bytes; con zigzag, 1.
    assert(cod(static_cast<std::uint64_t>(std::int64_t{-1})).size() == 10 && cod(pb::zigzag(-1)).size() == 1);
    assert(pb::zigzag(0) == 0 && pb::zigzag(-1) == 1 && pb::zigzag(1) == 2 && pb::zigzag(-2) == 3);
    // El mensaje Person: nombre, id y teléfono (mensaje anidado); el correo opcional se omite.
    Bytes tel, per;
    pb::campo_bytes(tel, 1, de_texto("555"));
    pb::campo_bytes(per, 1, de_texto("Ana"));
    pb::campo_entero(per, 2, 365);
    pb::campo_bytes(per, 4, tel);
    assert((per == Bytes{0x0a, 3, 'A', 'n', 'a', 0x10, 0xed, 2, 0x22, 5, 0x0a, 3, '5', '5', '5'}));
    // Un emisor nuevo añade el campo 9; el receptor antiguo lo salta.
    Bytes nuevo = pb::codifica(ejemplo);
    pb::campo_bytes(nuevo, 9, de_texto("novedad"));
    std::size_t ignorados = 0;
    assert(pb::descodifica(nuevo, &ignorados) == ejemplo && ignorados == 1);
}

void prueba_xml() {
    const std::string doc =
        "<?xml version=\"1.0\"?>\n<employee>\n <name>John Doe</name>\n <title>Head Bottle Washer</title>\n"
        " <id>123456789</id>\n <hiredate>\n  <day>5</day>\n  <month>June</month>\n  <year>1986</year>\n </hiredate>\n</employee>\n";
    using xml::Tipo;
    const xml::Regla esquema{"employee", Tipo::secuencia,
                             {{"name", Tipo::texto}, {"title", Tipo::texto}, {"id", Tipo::texto},
                              {"hiredate", Tipo::secuencia, {{"day", Tipo::entero}, {"month", Tipo::texto}, {"year", Tipo::entero}}}}};
    const xml::Elemento e = xml::Analizador(doc).documento();
    assert(xml::valida(e, esquema) && e.hijos[3].hijos[2].texto == "1986");
    std::string malo = doc;
    malo.replace(malo.find("1986"), 4, "MCMX");
    assert(!xml::valida(xml::Analizador(malo).documento(), esquema));  // bien formado, pero no válido
    assert(falla([] { xml::Analizador("<a><b>1</a></b>").documento(); }));  // mal formado
}

// ---------- Compresión sin pérdidas ----------

std::string rle(const std::string& s) {
    std::string r;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t j = i;
        while (j < s.size() && s[j] == s[i]) ++j;
        r += std::to_string(j - i) + s[i];
        i = j;
    }
    return r;
}

std::string diferencias(const std::string& s, bool respecto_al_anterior) {
    std::string r(1, s.at(0));
    for (std::size_t i = respecto_al_anterior ? 1 : 0; i < s.size(); ++i)
        r += std::to_string(s[i] - (respecto_al_anterior ? s[i - 1] : s[0]));
    return r;
}

// LZW: el receptor reconstruye el diccionario; solo viajan los índices.
std::vector<std::size_t> lzw(const std::string& s) {
    std::map<std::string, std::size_t> dic;
    for (int c = 0; c < 256; ++c) dic[std::string(1, static_cast<char>(c))] = static_cast<std::size_t>(c);
    std::vector<std::size_t> r;
    std::string w;
    for (const char c : s) {
        if (dic.contains(w + c)) {
            w += c;
        } else {
            r.push_back(dic[w]);
            const std::size_t n = dic.size();
            dic[w + c] = n;
            w = c;
        }
    }
    if (!w.empty()) r.push_back(dic[w]);
    return r;
}
std::string des_lzw(const std::vector<std::size_t>& v) {
    std::vector<std::string> dic;
    for (int c = 0; c < 256; ++c) dic.emplace_back(1, static_cast<char>(c));
    std::string r, previa;
    for (const std::size_t k : v) {
        if (k > dic.size() || (k == dic.size() && previa.empty())) throw std::runtime_error("índice desconocido");
        // El índice puede ser el de la entrada que se está creando ahora mismo.
        const std::string actual = k < dic.size() ? dic[k] : previa + previa[0];
        r += actual;
        if (!previa.empty()) dic.push_back(previa + actual[0]);
        previa = actual;
    }
    return r;
}
std::size_t bits_lzw(const std::vector<std::size_t>& v) {
    std::size_t bits = 0;
    for (std::size_t i = 0; i < v.size(); ++i) bits += static_cast<std::size_t>(std::bit_width(255 + i));
    return bits;
}

void prueba_sin_perdidas() {
    const std::string s = "AAABBCDDDD";
    assert(rle(s) == "3A2B1C4D");
    assert(diferencias(s, false) == "A0001123333" && diferencias(s, true) == "A001011000");
    assert(rle("ABCD").size() == 8);  // sin repeticiones, el doble

    std::string texto;
    for (int i = 0; i < 400; ++i)
        texto += "if (paquete[" + std::to_string(i % 37) + "].llegada < ahora) entrega(paquete[" + std::to_string(i % 37) + "]);\n";
    const auto v = lzw(texto);
    assert(des_lzw(v) == texto && des_lzw(lzw("aaaaaaa")) == "aaaaaaa");
    std::cout << "LZW: " << texto.size() << " bytes a " << bits_lzw(v) / 8 << ", sin enviar el diccionario\n";
    std::mt19937 g(1);
    std::string azar;
    for (int i = 0; i < 20000; ++i) azar += static_cast<char>(g() % 256);
    assert(des_lzw(lzw(azar)) == azar && bits_lzw(lzw(azar)) > 8 * azar.size());  // el azar no se comprime
}

// ---------- JPEG en miniatura ----------

struct Plano {
    int ancho, alto;
    std::vector<double> v;
    Plano(int a, int h) : ancho(a), alto(h), v(static_cast<std::size_t>(a * h), 0.0) {}
    double& en(int x, int y) { return v[static_cast<std::size_t>(y * ancho + x)]; }
    double en(int x, int y) const { return v[static_cast<std::size_t>(y * ancho + x)]; }
    // Lectura fuera del borde: se repite el píxel más cercano.
    double pegado(int x, int y) const { return en(std::clamp(x, 0, ancho - 1), std::clamp(y, 0, alto - 1)); }
};

using Bloque = std::array<std::array<double, 8>, 8>;
using Indices = std::array<int, 64>;

// La suma bidimensional es separable: una dimensión y luego la otra.
template <int N>
using Matriz = std::array<std::array<double, static_cast<std::size_t>(N)>, static_cast<std::size_t>(N)>;

template <int N>
Matriz<N> dct(const Matriz<N>& e, double factor, bool inversa) {
    constexpr auto n = static_cast<std::size_t>(N);
    static const Matriz<N> base = [] {  // base[i][x] = C(i) cos((2x+1) i pi / 2N)
        Matriz<N> b{};
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t x = 0; x < n; ++x)
                b[i][x] = (i == 0 ? std::numbers::sqrt2 / 2 : 1.0) *
                          std::cos(static_cast<double>((2 * x + 1) * i) * std::numbers::pi / (2.0 * N));
        return b;
    }();
    const auto c = [&](std::size_t s, std::size_t t) { return inversa ? base[t][s] : base[s][t]; };
    Matriz<N> m{}, r{};
    for (std::size_t s = 0; s < n; ++s)
        for (std::size_t y = 0; y < n; ++y)
            for (std::size_t x = 0; x < n; ++x) m[s][y] += c(s, x) * e[x][y];
    for (std::size_t s = 0; s < n; ++s)
        for (std::size_t t = 0; t < n; ++t) {
            for (std::size_t y = 0; y < n; ++y) r[s][t] += c(t, y) * m[s][y];
            r[s][t] *= factor;
        }
    return r;
}

template <int N>
double error_ida_y_vuelta(double factor) {
    std::mt19937 g(7);
    std::uniform_real_distribution<double> u(-128, 128);
    Matriz<N> a{};
    for (auto& f : a)
        for (double& x : f) x = u(g);
    const Matriz<N> b = dct<N>(dct<N>(a, factor, false), factor, true);
    double m = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = 0; j < a.size(); ++j) m = std::max(m, std::abs(a[i][j] - b[i][j]));
    return m;
}

int cuanto(int i, int j) { return 3 + 2 * (i + j); }  // la tabla del libro

int redondea(double x) { return static_cast<int>(x >= 0 ? std::floor(x + 0.5) : std::ceil(x - 0.5)); }
int redondea_literal(double x) { return static_cast<int>(x >= 0 ? std::floor(x + 0.5) : std::floor(x - 0.5)); }

// Recorrido en zigzag: diagonales de sentido alterno.
std::array<std::pair<int, int>, 64> zigzag() {
    std::array<std::pair<int, int>, 64> r;
    std::size_t k = 0;
    for (int d = 0; d < 15; ++d)
        for (int t = 0; t <= d; ++t) {
            const int i = d % 2 == 0 ? d - t : t, j = d - i;  // i, fila; j, columna
            if (i < 8 && j < 8) r[k++] = {i, j};
        }
    return r;
}
const auto orden_zigzag = zigzag();

// Símbolo = 16 * ceros anteriores + número de bits del valor; después, los bits.
struct Codigo {
    int simbolo;
    int valor;
};
int categoria(int v) { return static_cast<int>(std::bit_width(static_cast<unsigned>(std::abs(v)))); }

std::vector<Codigo> a_simbolos(const std::vector<Indices>& bloques) {
    std::vector<Codigo> r;
    int previo = 0;
    for (const Indices& b : bloques) {
        r.push_back({1000 + categoria(b[0] - previo), b[0] - previo});  // DC: diferencia
        previo = b[0];
        int ceros = 0;
        for (std::size_t k = 1; k < 64; ++k) {
            if (b[k] == 0) {
                ++ceros;
                continue;
            }
            for (; ceros > 15; ceros -= 16) r.push_back({15 * 16, 0});
            r.push_back({16 * ceros + categoria(b[k]), b[k]});
            ceros = 0;
        }
        if (ceros > 0) r.push_back({0, 0});  // fin de bloque
    }
    return r;
}
std::vector<Indices> de_simbolos(const std::vector<Codigo>& s) {
    std::vector<Indices> r;
    int previo = 0;
    for (std::size_t p = 0; p < s.size();) {
        Indices b{};
        b[0] = previo += s[p++].valor;
        for (std::size_t k = 1; k < 64;) {
            const Codigo c = s.at(p++);
            if (c.simbolo == 0) break;
            k += static_cast<std::size_t>(c.simbolo / 16);
            b.at(k++) = c.valor;  // el símbolo 15*16 aporta 15 ceros más este
        }
        r.push_back(b);
    }
    return r;
}

// Longitud total con un código de Huffman hecho para estos símbolos: es la suma
// de los pesos de las fusiones. Se añaden 2 bytes por símbolo para la tabla.
std::size_t bits_huffman(const std::vector<Codigo>& s) {
    std::map<int, std::size_t> frec;
    std::size_t bits = 0;
    for (const Codigo& c : s) {
        ++frec[c.simbolo];
        bits += static_cast<std::size_t>(categoria(c.valor));
    }
    std::priority_queue<std::size_t, std::vector<std::size_t>, std::greater<>> cola;
    for (const auto& [sim, f] : frec) cola.push(f);
    if (cola.size() == 1) bits += cola.top();
    while (cola.size() > 1) {
        const std::size_t a = cola.top();
        cola.pop();
        const std::size_t b = cola.top();
        cola.pop();
        bits += a + b;
        cola.push(a + b);
    }
    return bits + 16 * frec.size();
}

struct Codificado {
    Plano reconstruido;
    std::size_t bits;
    double error_coef;  // suma de cuadrados del error en frecuencia
    std::size_t no_nulos;
};

Codificado comprime(const Plano& p, double escala, int (*redondeo)(double) = redondea) {
    Codificado r{Plano(p.ancho, p.alto), 0, 0, 0};
    std::vector<Indices> bloques;
    for (int by = 0; by < p.alto; by += 8)
        for (int bx = 0; bx < p.ancho; bx += 8) {
            Bloque b{};
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 8; ++x) b[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = p.en(bx + x, by + y);
            const Bloque f = dct<8>(b, 0.25, false);
            Indices q{};
            for (std::size_t k = 0; k < 64; ++k) {
                const auto [i, j] = orden_zigzag[k];
                const double c = f[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
                q[k] = redondeo(c / (escala * cuanto(i, j)));
                r.error_coef += std::pow(c - q[k] * escala * cuanto(i, j), 2);
                r.no_nulos += q[k] != 0 ? 1 : 0;
            }
            bloques.push_back(q);
        }
    const std::vector<Codigo> s = a_simbolos(bloques);
    const std::vector<Indices> vuelta = de_simbolos(s);  // la última fase no pierde nada
    assert(vuelta == bloques);
    r.bits = bits_huffman(s);
    std::size_t n = 0;
    for (int by = 0; by < p.alto; by += 8)
        for (int bx = 0; bx < p.ancho; bx += 8, ++n) {
            Bloque f{};
            for (std::size_t k = 0; k < 64; ++k) {
                const auto [i, j] = orden_zigzag[k];
                f[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = vuelta[n][k] * escala * cuanto(i, j);
            }
            const Bloque b = dct<8>(f, 0.25, true);
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 8; ++x)
                    r.reconstruido.en(bx + x, by + y) = b[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
        }
    return r;
}

double error_cuadratico(const Plano& a, const Plano& b) {
    double s = 0;
    for (std::size_t i = 0; i < a.v.size(); ++i) s += (a.v[i] - b.v[i]) * (a.v[i] - b.v[i]);
    return s;
}
double psnr(const Plano& a, const Plano& b) {
    return 10 * std::log10(255.0 * 255.0 * static_cast<double>(a.v.size()) / error_cuadratico(a, b));
}

using Color = std::array<double, 3>;
Color a_yuv(const Color& c) {
    const double y = 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2];
    return {y, (c[2] - y) * 0.565, (c[0] - y) * 0.713};
}
Color a_rgb(const Color& c) {
    const double b = c[0] + c[1] / 0.565, r = c[0] + c[2] / 0.713;
    return {r, (c[0] - 0.299 * r - 0.114 * b) / 0.587, b};
}

Plano submuestrea(const Plano& p) {
    Plano r(p.ancho / 2, p.alto / 2);
    for (int y = 0; y < r.alto; ++y)
        for (int x = 0; x < r.ancho; ++x)
            r.en(x, y) = (p.en(2 * x, 2 * y) + p.en(2 * x + 1, 2 * y) + p.en(2 * x, 2 * y + 1) + p.en(2 * x + 1, 2 * y + 1)) / 4;
    return r;
}

// Escena sintética: cielo en degradado, disco claro y textura suave.
Color escena(int x, int y) {
    const double cx = x - 150, cy = y - 90;
    if (cx * cx + cy * cy < 45 * 45) return {230 - cy, 190 + cx / 2, 60};
    const double t = 12 * std::sin(x / 9.0) * std::cos(y / 13.0);
    return {60 + y / 3.0 + t, 110 + y / 4.0 + t, 200 - y / 3.0 + t};
}

void prueba_dct() {
    // El factor del libro, 1/raíz(2N), solo da una inversa exacta con N = 8.
    assert(error_ida_y_vuelta<8>(1 / std::sqrt(16.0)) < 1e-10);
    assert(error_ida_y_vuelta<4>(1 / std::sqrt(8.0)) > 1);
    assert(error_ida_y_vuelta<4>(2.0 / 4) < 1e-10 && error_ida_y_vuelta<16>(2.0 / 16) < 1e-10);
    // DC = 8 veces la media.
    Bloque b{};
    double suma = 0;
    for (std::size_t i = 0; i < 8; ++i)
        for (std::size_t j = 0; j < 8; ++j) suma += b[i][j] = static_cast<double>(i * i + 3 * j);
    assert(std::abs(dct<8>(b, 0.25, false)[0][0] - 8 * suma / 64) < 1e-9);
    // Cuantificación: 25 con cuanto 3 da 8 y vuelve como 24.
    assert(redondea(25 / 3.0) == 8);
    assert(redondea(-2.3) == -2 && redondea_literal(-2.3) == -3 && redondea_literal(-0.1) == -1);
    assert((orden_zigzag[1] == std::pair{0, 1} && orden_zigzag[2] == std::pair{1, 0} && orden_zigzag[3] == std::pair{2, 0}));
    assert((orden_zigzag[63] == std::pair{7, 7}));
}

void prueba_jpeg() {
    const Color blanco = a_yuv({255, 255, 255});
    assert(std::abs(blanco[0] - 255) < 1e-9 && std::abs(blanco[1]) < 1e-9 && std::abs(blanco[2]) < 1e-9);
    const Color c = a_rgb(a_yuv({12, 200, 97}));
    assert(std::abs(c[0] - 12) < 1e-9 && std::abs(c[1] - 200) < 1e-9 && std::abs(c[2] - 97) < 1e-9);

    constexpr int lado = 256;
    std::array<Plano, 3> yuv{Plano(lado, lado), Plano(lado, lado), Plano(lado, lado)};
    for (int y = 0; y < lado; ++y)
        for (int x = 0; x < lado; ++x) {
            const Color k = a_yuv(escena(x, y));
            for (std::size_t i = 0; i < 3; ++i) yuv[i].en(x, y) = std::round(k[i]);
        }
    const Plano u = submuestrea(yuv[1]), v = submuestrea(yuv[2]);
    const std::size_t original = 24 * lado * lado;
    assert(2 * 8 * (yuv[0].v.size() + u.v.size() + v.v.size()) == original);  // 4:2:0 reduce a la mitad
    std::cout << std::fixed << std::setprecision(1) << "JPEG en miniatura (razón, PSNR de Y):";
    double razon_previa = 0, psnr_previa = 1e9;
    for (const double e : {0.5, 1.0, 2.0, 4.0, 8.0}) {
        const Codificado y = comprime(yuv[0], e);
        // La DCT conserva la suma de cuadrados: el error es el de cuantificar.
        assert(std::abs(y.error_coef - error_cuadratico(yuv[0], y.reconstruido)) < 1e-6 * y.error_coef);
        const double razon = static_cast<double>(original) / static_cast<double>(y.bits + comprime(u, e).bits + comprime(v, e).bits);
        const double calidad = psnr(yuv[0], y.reconstruido);
        assert(razon > razon_previa && calidad < psnr_previa);
        razon_previa = razon;
        psnr_previa = calidad;
        std::cout << "  x" << e << ' ' << razon << ':' << 1 << ' ' << calidad << " dB";
    }
    const Codificado bien = comprime(yuv[0], 1), mal = comprime(yuv[0], 1, redondea_literal);
    std::cout << "\nRedondeo simétrico: " << bien.no_nulos << " coeficientes no nulos y " << bien.bits / 8 << " bytes; literal: "
              << mal.no_nulos << " y " << mal.bits / 8 << "; PSNR " << psnr(yuv[0], bien.reconstruido) << " y "
              << psnr(yuv[0], mal.reconstruido) << " dB\n";
    assert(mal.no_nulos > 3 * bien.no_nulos && mal.bits > bien.bits);
    assert(psnr(yuv[0], mal.reconstruido) < psnr(yuv[0], bien.reconstruido));
}

// ---------- Vídeo: cuadros I, P y B ----------

// Referencias de cada cuadro: P, la I o P anterior; B, además la siguiente.
std::vector<std::vector<std::size_t>> referencias(const std::string& g) {
    std::vector<std::vector<std::size_t>> r(g.size());
    for (std::size_t i = 0; i < g.size(); ++i) {
        if (g[i] == 'I') continue;
        std::size_t a = i;
        while (a > 0 && g[a - 1] == 'B') --a;
        if (a == 0) throw std::runtime_error("falta la referencia anterior");
        r[i].push_back(a - 1);
        if (g[i] == 'B') {
            std::size_t s = i;
            while (s < g.size() && g[s] == 'B') ++s;
            if (s == g.size()) throw std::runtime_error("falta la referencia posterior");
            r[i].push_back(s);
        }
    }
    return r;
}
std::vector<std::size_t> orden_de_envio(const std::string& g) {
    const auto ref = referencias(g);
    std::vector<std::size_t> r;
    std::vector<bool> hecho(g.size(), false);
    for (std::size_t i = 0; i < g.size(); ++i)
        if (g[i] != 'B') {
            r.push_back(i);
            for (std::size_t j = 0; j < i; ++j)
                if (g[j] == 'B' && !hecho[j]) {
                    r.push_back(j);
                    hecho[j] = true;
                }
        }
    return r;
}
std::size_t perdidos(const std::string& g, std::size_t cual) {
    const auto ref = referencias(g);
    std::vector<bool> mal(g.size(), false);
    mal[cual] = true;
    for (const std::size_t i : orden_de_envio(g))
        for (const std::size_t j : ref[i])
            if (mal[j]) mal[i] = true;
    return static_cast<std::size_t>(std::count(mal.begin(), mal.end(), true));
}
// Espera del primer B, en cuadros, hasta que existe su referencia posterior.
std::size_t espera_maxima(const std::string& g) {
    std::size_t m = 0;
    const auto ref = referencias(g);
    for (std::size_t i = 0; i < g.size(); ++i)
        for (const std::size_t j : ref[i])
            if (j > i) m = std::max(m, j - i);
    return m;
}

Plano cuadro(int t) {  // el fondo se desplaza (1,0) y un objeto con textura, (3,2)
    Plano p(96, 64);
    for (int y = 0; y < p.alto; ++y)
        for (int x = 0; x < p.ancho; ++x) {
            const int fx = x + t;
            double v = 120 + 40 * std::sin(fx / 5.0) * std::cos(y / 7.0);
            const int ox = x - 3 * t - 10, oy = y - 2 * t - 8;
            if (ox >= 0 && ox < 24 && oy >= 0 && oy < 20) v = 60 + 90 * ((ox / 3 + oy / 4) % 2);
            p.en(x, y) = std::round(v);
        }
    return p;
}

struct Vector2 {
    int x, y;
};
Vector2 busca_movimiento(const Plano& actual, const Plano& ref, int bx, int by, int radio) {
    Vector2 mejor{0, 0};
    double coste = 1e18;
    for (int dy = -radio; dy <= radio; ++dy)
        for (int dx = -radio; dx <= radio; ++dx) {
            double s = 0.01 * (std::abs(dx) + std::abs(dy));  // a igualdad, el más corto
            for (int y = 0; y < 16 && s < coste; ++y)
                for (int x = 0; x < 16; ++x) s += std::abs(actual.en(bx + x, by + y) - ref.pegado(bx + x + dx, by + y + dy));
            if (s < coste) {
                coste = s;
                mejor = {dx, dy};
            }
        }
    return mejor;
}

struct Video {
    std::array<std::size_t, 3> bits{};     // I, P, B
    std::array<std::size_t, 3> cuadros{};
    double psnr_min = 1e9;
    std::size_t total() const { return bits[0] + bits[1] + bits[2]; }
};

Video codifica_video(const std::string& g, bool con_movimiento = true) {
    const auto ref = referencias(g);
    std::vector<Plano> rec(g.size(), Plano(96, 64));
    Video r;
    for (const std::size_t i : orden_de_envio(g)) {
        const Plano actual = cuadro(static_cast<int>(i));
        Plano pred(96, 64);
        std::size_t bits = 0;
        if (!ref[i].empty()) {
            for (int by = 0; by < 64; by += 16)
                for (int bx = 0; bx < 96; bx += 16)
                    for (const std::size_t j : ref[i]) {
                        // F_c = (F_p(x+x_p, y+y_p) + F_f(x+x_f, y+y_f)) / 2 + delta
                        const Vector2 m = con_movimiento ? busca_movimiento(actual, rec[j], bx, by, 12) : Vector2{0, 0};
                        bits += 10;  // dos componentes entre -12 y 12, 5 bits cada una
                        for (int y = by; y < by + 16; ++y)
                            for (int x = bx; x < bx + 16; ++x)
                                pred.en(x, y) += rec[j].pegado(x + m.x, y + m.y) / static_cast<double>(ref[i].size());
                    }
        }
        Plano delta(96, 64);
        for (std::size_t k = 0; k < delta.v.size(); ++k) delta.v[k] = actual.v[k] - pred.v[k];
        const Codificado c = comprime(delta, 1);
        for (std::size_t k = 0; k < delta.v.size(); ++k) rec[i].v[k] = pred.v[k] + c.reconstruido.v[k];
        const std::size_t tipo = g[i] == 'I' ? 0 : g[i] == 'P' ? 1 : 2;
        r.bits[tipo] += bits + c.bits;
        ++r.cuadros[tipo];
        r.psnr_min = std::min(r.psnr_min, psnr(actual, rec[i]));
    }
    return r;
}

void prueba_video() {
    std::string envio;
    for (const std::size_t i : orden_de_envio("IBBPBBI")) envio += "IBBPBBI"[i];
    assert(envio == "IPBBIBB");
    assert(espera_maxima("IBBBBPBBBBI") == 4 && espera_maxima("IPPPPI") == 0);
    // Pérdidas: un B solo se pierde él; la I arrastra a todo lo que depende de ella.
    assert(perdidos("IBBPBBI", 1) == 1 && perdidos("IBBPBBI", 0) == 6 && perdidos("IBBPBBI", 3) == 5);
    assert(perdidos("IIIIIII", 0) == 1 && perdidos("IPPPPI", 0) == 5);

    const Plano a = cuadro(0), b = cuadro(1);
    const Vector2 m = busca_movimiento(b, a, 16, 16, 7);
    assert(m.x == -3 && m.y == -2);  // el macrobloque cae dentro del objeto

    const Video i = codifica_video("IIIIIIIIII"), p = codifica_video("IPPPPPPPPP"), x = codifica_video("IBBPBBPBBP"),
                quieto = codifica_video("IPPPPPPPPP", false);
    std::cout << "Vídeo de 10 cuadros, bytes: solo I " << i.total() / 8 << "; I y P sin movimiento " << quieto.total() / 8
              << "; I y P " << p.total() / 8 << "; I, P y B " << x.total() / 8 << "; PSNR mínima " << i.psnr_min << ", "
              << quieto.psnr_min << ", " << p.psnr_min << ", " << x.psnr_min << " dB\n";
    std::cout << "  medias en IBBPBBPBBP: I " << x.bits[0] / 8 / x.cuadros[0] << ", P " << x.bits[1] / 8 / x.cuadros[1] << ", B "
              << x.bits[2] / 8 / x.cuadros[2] << " bytes\n";
    assert(p.total() < quieto.total() && p.total() < i.total());

    // Aritmética del libro: con I a 30:1 y GOP de 15, P y B entre 3 y 5 veces menores.
    const auto media = [](double k) { return 15 / (1 / 30.0 + 14 / (30.0 * k)); };
    std::cout << "Razón media de un GOP de 15: " << media(3) << " a " << media(5) << '\n';
    assert(media(3) > 75 && media(3) < 80 && media(5) > 115 && media(5) < 120);
    assert(15 / (1 / 30.0 + 14 / (30.0 / 3)) < 11);  // la lectura literal no llega a 90
}

// ---------- Difusión adaptable ----------

struct Reproduccion {
    double parado = 0;      // segundos detenido, sin contar el arranque
    double tasa_media = 0;  // Mbps
    int cambios = 0;
};

// Trozos de 4 s; la red ofrece ancho(t) Mbps. nivel < 0: se adapta por el búfer.
Reproduccion difunde(const std::function<double(double)>& ancho, int nivel) {
    const std::vector<double> tasas{0.5, 1, 2, 4, 8};
    constexpr double trozo = 4, bajo = 24, alto = 30, tope = 40, dt = 0.01;
    constexpr int trozos = 150;
    Reproduccion r;
    double t = 0, bufer = 0, medida = 0;  // medida: tasa del último trozo
    std::size_t q = nivel < 0 ? 0 : static_cast<std::size_t>(nivel);
    for (int k = 0; k < trozos; ++k) {
        if (nivel < 0 && k > 0) {
            const std::size_t antes = q;
            // Sube si sobra búfer y la medida lo permite; baja hasta lo medido si falta.
            if (bufer > alto && q + 1 < tasas.size() && tasas[q + 1] <= medida) ++q;
            while (bufer < bajo && q > 0 && tasas[q] > medida) --q;
            r.cambios += q != antes ? 1 : 0;
        }
        const double inicio = t;
        for (double falta = tasas[q] * trozo; falta > 0; t += dt) {
            falta -= ancho(t) * dt;
            if (k > 0 && bufer < dt) r.parado += dt;
            bufer = std::max(0.0, bufer - dt);
        }
        medida = tasas[q] * trozo / (t - inicio);
        bufer += trozo;
        if (bufer > tope) {  // búfer lleno: el receptor espera para pedir más
            t += bufer - tope;
            bufer = tope;
        }
        r.tasa_media += tasas[q] / trozos;
    }
    return r;
}

void prueba_difusion() {
    // 5 Mbps, con una caída a 0,7 Mbps entre los segundos 200 y 320.
    const auto red = [](double t) { return t >= 200 && t < 320 ? 0.7 : 5.0; };
    const Reproduccion a = difunde(red, -1), f = difunde(red, 3), b = difunde(red, 0);
    std::cout << "Difusión: adaptable, " << a.tasa_media << " Mbps y " << a.parado << " s parada (" << a.cambios
              << " cambios); fija a 4 Mbps, " << f.parado << " s; fija a 0,5 Mbps, " << b.parado << " s\n";
    assert(a.parado == 0 && a.tasa_media > 3 && f.parado > 60 && b.parado == 0);
}

void prueba_cuentas() {
    assert(1080 * 1920 * 24 == 49766400);
    assert(2 * 44100 * 16 == 1411200);
    const double cd = 1411.2;
    std::cout << "Factores reales de MPEG audio: " << cd / 384 << ", " << cd / 192 << ", " << cd / 128 << '\n';
    assert(cd / 384 < 4 && cd / 192 < 8 && cd / 128 < 12);
}

int main() {
    prueba_formatos();
    prueba_ber();
    prueba_ndr();
    prueba_protobuf();
    prueba_xml();
    prueba_sin_perdidas();
    prueba_dct();
    prueba_jpeg();
    prueba_video();
    prueba_difusion();
    prueba_cuentas();
    std::cout << "Capítulo 10: todas las comprobaciones superadas\n";
}
