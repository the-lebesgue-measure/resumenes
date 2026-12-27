# Código de «Redes de computadoras»

Cada fichero programa la teoría de un capítulo del resumen y la comprueba con `assert`:
si el programa termina con código 0, todas las comprobaciones se han superado.

| Fichero | Contenido |
|---|---|
| `cap01_fundamentos.cpp` | Capítulo 1: fundamentos (rendimiento, multiplexación, congestión, encapsulación, jitter y sockets TCP) |
| `cap02_enlaces.cpp` | Capítulo 2: enlaces directos (codificación, entramado, suma de Internet, CRC, código de Hamming, ventana deslizante y contienda en Ethernet) |
| `cap03_conmutacion.cpp` | Capítulo 3: conmutación (circuitos virtuales, encaminamiento desde el origen, conmutadores que aprenden, árbol de expansión y etiquetas VLAN) |
| `cap04_ip.cpp` | Capítulo 4: IP (prefijos y tabla de reenvío, subredes, cabecera IPv4, fragmentación, ARP, DHCP, NAT, túneles e IPv6) |
| `cap05_encaminamiento.cpp` | Capítulo 5: encaminamiento (vector de distancias, estado de enlace, agregación por proveedor y BGP) |
| `cap06_implementacion.cpp` | Capítulo 6: conmutadores por dentro, SDN, multicast, MPLS y movilidad |
| `cap07_transporte.cpp` | Capítulo 7: transporte (UDP, máquina de estados de TCP, control de flujo, QUIC, RPC y RTP) |
| `cap08_congestion.cpp` | Capítulo 8: control de congestión (Tahoe, Reno, NewReno, SACK, Vegas, RED, CoDel, CUBIC, DCTCP y BBR) |
| `cap09_colas_qos.cpp` | Capítulo 9: colas y calidad de servicio (WFQ, déficit por turnos, cubo de fichas, RSVP y servicios diferenciados) |
| `cap10_datos.cpp` | Capítulo 10: formatos y compresión (XDR, BER, Protocol Buffers, RLE, JPEG y vídeo) |
| `cap11_seguridad.cpp` | Capítulo 11: seguridad de los protocolos (HMAC, Kerberos, certificados, TLS en miniatura, WPA2, cortafuegos y DNSSEC) |
| `cap12_aplicaciones.cpp` | Capítulo 12: aplicaciones (correo, HTTP, DNS, SNMP, redes superpuestas y CDN) |

`cap01_fundamentos.cpp` abre una conexión TCP en la propia máquina (127.0.0.1), en un puerto libre que elige el sistema.

## Compilar y ejecutar

Con CMake (3.25 o posterior) y un compilador de C++23 (probado con GCC 13.3 en Linux):

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Un fichero suelto (en Windows con MinGW, añadir `-lws2_32 -static`):

```sh
g++ -std=c++23 -O2 -Wall -Wextra -Werror -pedantic -pthread cap01_*.cpp -o cap01 && ./cap01
```
