# Código de «C++ II: la biblioteca estándar»

Cada fichero programa la teoría de un capítulo del resumen y la comprueba con `assert`:
si el programa termina con código 0, todas las comprobaciones se han superado.

| Fichero | Contenido |
|---|---|
| `cap01_cadenas_es.cpp` | Capítulo 1: cadenas y entrada/salida |
| `cap02_contenedores.cpp` | Capítulo 2: contenedores |
| `cap03_iteradores_algoritmos.cpp` | Capítulo 3: iteradores y algoritmos |
| `cap04_utilidades.cpp` | Capítulo 4: utilidades |
| `cap05_metaprogramacion.cpp` | Capítulo 5: metaprogramación |
| `cap06_concurrencia.cpp` | Capítulo 6: concurrencia en la biblioteca estándar |
| `cap07_catalogo_algoritmos.cpp` | Capítulo 7: catálogo de algoritmos de la STL (Duffy, caps. 17--18) |

## Compilar y ejecutar

Con CMake (3.25 o posterior) y un compilador de C++23 (probado con GCC 15.1, MSYS2 UCRT64):

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Un fichero suelto:

```sh
g++ -std=c++23 -O2 -Wall -Wextra -Werror -pedantic -pthread cap01_*.cpp -o cap01 && ./cap01
```

En MinGW conviene añadir `-static`: si en el `PATH` aparece antes otra copia más antigua de
`libstdc++-6.dll`, el ejecutable no arranca (código 127) al faltarle símbolos nuevos, como los de
`std::atomic::wait`.
