# Código de «Procesos estocásticos»

Cada fichero programa y **simula** la teoría de un capítulo del resumen y la comprueba con `assert`:
si el programa termina con código 0, todas las comprobaciones se han superado. Las simulaciones usan
semillas fijas, de modo que los resultados son reproducibles, y las tolerancias son de varios errores
típicos de Monte Carlo.

| Fichero | Qué se comprueba |
|---|---|
| `cap01_fundamentos.cpp` | Paseo simple: media, varianza y covarianza `min(m,n)·4pq`; identidad de Wald en un tiempo de parada |
| `cap02_cadenas_discretas.cpp` | Chapman–Kolmogorov, simulación por inversión de la fila de `P`, ruina del jugador (probabilidad y duración) |
| `cap03_largo_plazo.cpp` | Equilibrio detallado de un nacimiento y muerte, variación total decreciente, teorema ergódico y fórmula de Kac |
| `cap04_paseos_aleatorios.cpp` | `P(S_2n = 0)`, probabilidad de llegada como voltaje armónico, resistencia efectiva y probabilidad de escape |
| `cap05_poisson.cpp` | `E N = Var N = λt`, adelgazamiento independiente, llegadas condicionadas uniformes, Poisson compuesto |
| `cap06_renovacion.cpp` | `m(t) = e^t − 1` para la uniforme, `N(t)/t → 1/μ`, paradoja de la inspección, disponibilidad de un proceso alterno |
| `cap07_cadenas_continuas.cpp` | `π Q = 0`, `P(t) = e^{tQ}` por uniformización contra la simulación, fracciones de tiempo a largo plazo |
| `cap08_colas.cpp` | M/M/1 por la recursión de Lindley: `W`, `L` y la ley de Little; M/D/1 contra Pollaczek–Khinchine |
| `cap09_ramificacion.cpp` | Galton–Watson con descendencia Poisson: probabilidad de extinción como punto fijo de `G`, `E Z_n = m^n` |
| `cap10_martingalas.cpp` | Parada opcional: `b/(a+b)`, `E τ = ab`, `S² − n` y `(q/p)^S` como martingalas paradas |
| `cap11_estacionarios.cpp` | Covarianza de la oscilación armónica aleatoria, densidad espectral de `a^{|n|}`, ergodicidad de un AR(1) |
| `cap12_browniano_levy.cpp` | Principio de reflexión, salida de una banda con deriva, `E τ_a = a/μ`, martingala exponencial, suma de Itô, función característica de un Lévy |
| `cap13_simulacion.cpp` | Inversión, Box–Muller, rechazo, muestreo por importancia; órdenes fuerte (EM ½, Milstein 1) y débil (EM 1) |
| `cap14_mcmc.cpp` | Metropolis–Hastings con propuesta no simétrica, Gibbs para Ising 3×3 contra la enumeración exacta, Propp–Wilson |
| `cap15_filtrado.cpp` | Kalman y RTS contra la posterior gaussiana exacta en bloque; filtro de partículas bootstrap contra Kalman |
| `cap16_aplicaciones.cpp` | Reparación mínima (Poisson no homogéneo) y renovación preventiva óptima, Black–Scholes por Monte Carlo, logístico estocástico |

## Compilar y ejecutar

Con CMake (3.25 o posterior) y un compilador de C++23 (probado con GCC 15.1, MSYS2 UCRT64):

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Un fichero suelto:

```sh
g++ -std=c++23 -O2 -Wall -Wextra -Werror -pedantic cap05_poisson.cpp -o cap05 && ./cap05
```

En MinGW conviene añadir `-static`, porque si en el `PATH` aparece antes otra copia más antigua de
`libstdc++-6.dll` el ejecutable no arranca. En Windows `long` es de 32 bits: los contadores grandes
usan `long long`, y π se toma de `std::numbers::pi`.
