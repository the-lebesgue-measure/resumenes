# Código de «C++ I: el lenguaje»

Cada fichero programa la teoría de un capítulo del resumen y la comprueba con `assert`:
si el programa termina con código 0, todas las comprobaciones se han superado.

| Fichero | Contenido |
|---|---|
| `cap01_fundamentos.cpp` | Capítulo 1: fundamentos |
| `cap02_funciones.cpp` | Capítulo 2: funciones |
| `cap03_clases.cpp` | Capítulo 3: clases |
| `cap04_memoria.cpp` | Capítulo 4: memoria |
| `cap05_valores_movimiento.cpp` | Capítulo 5: valores, constantes y movimiento |
| `cap06_organizacion.cpp` | Capítulo 6: organización del código |
| `cap07_plantillas.cpp` | Capítulo 7: plantillas |
| `cap08_errores.cpp` | Capítulo 8: errores |
| `cap09_correccion_pruebas.cpp` | Capítulo 9: corrección, pruebas y práctica profesional |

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
