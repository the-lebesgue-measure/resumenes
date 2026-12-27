# Código de «C++ III: diseño genérico y patrones»

Cada fichero programa la teoría de un capítulo del resumen y la comprueba con `assert`:
si el programa termina con código 0, todas las comprobaciones se han superado.

| Fichero | Contenido |
|---|---|
| `cap01_tipos_regulares.cpp` | Capítulo 1: valores y tipos regulares (Stepanov--McJones, cap. 1--4) |
| `cap02_transformaciones_algebra.cpp` | Capítulo 2: transformaciones y estructuras algebraicas (Stepanov--McJones, caps. 2, 3 y 5) |
| `cap03_politicas_typelists.cpp` | Capítulo 3: diseño basado en políticas y listas de tipos (Alexandrescu, caps. 1--3) |
| `cap04_componentes.cpp` | Capítulo 4: componentes genéricos (Alexandrescu, caps. 4--11) |
| `cap05_patrones_creacion_estructura.cpp` | Capítulo 5: patrones de creación y de estructura (Gamma et al.) |
| `cap06_patrones_comportamiento.cpp` | Capítulo 6: patrones de comportamiento (Gamma et al.) y diseño multiparadigma |
| `cap07_caso_valoracion.cpp` | Capítulo 7: caso de estudio, una biblioteca de valoración (Joshi, caps. 1--10 y 14) |
| `cap08_seguridad_excepciones.cpp` | Capítulo 8: seguridad frente a excepciones (Joshi, cap. 13) |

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
