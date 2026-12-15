# Código de «C++ IV: rendimiento, numérica y paralelismo»

Cada fichero programa la teoría de un capítulo del resumen y la comprueba con `assert`:
si el programa termina con código 0, todas las comprobaciones se han superado.

| Fichero | Contenido |
|---|---|
| `cap01_procesador.cpp` | Capítulo 1: el procesador |
| `cap02_memoria.cpp` | Capítulo 2: la jerarquía de memoria |
| `cap03_aritmetica.cpp` | Capítulo 3: aritmética de ordenador |
| `cap04_teoria_paralela.cpp` | Capítulo 4: teoría del paralelismo |
| `cap05_concurrencia.cpp` | Capítulo 5: concurrencia en C++ |
| `cap06_openmp.cpp` | Capítulo 6: OpenMP. Compilar con -fopenmp |
| `cap07_colectivas.cpp` | Capítulo 7: paso de mensajes |

`cap06_openmp.cpp` necesita OpenMP (`-fopenmp`); si CMake no lo encuentra, lo omite con un aviso.
No hay programa MPI: `cap07_colectivas.cpp` simula los procesos con hilos y buzones para ilustrar
los algoritmos de las operaciones colectivas (difusión por doblado recursivo, allreduce en mariposa,
intercambio en anillo sin interbloqueo). Los tiempos que imprimen los programas dependen de la máquina;
las comprobaciones (`assert`) no.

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
