# Resúmenes

El repositorio reúne tres grupos de documentos en LaTeX: los resúmenes de los cursos de la Universidad de
Costa Rica (UCR), los trabajos propios y una serie de resúmenes de materia en formato de libro
(matemáticas, computación, economía, finanzas y neurociencia).

Se publican únicamente los PDF compilados, las bibliografías (`.bib`) y los archivos README. Los fuentes
`.tex` y los archivos auxiliares de LaTeX se mantienen en local y están excluidos mediante `.gitignore`.

## Organización

```
resumenes/
├── UCR/                     Resúmenes de los cursos de la UCR
│   └── semestre_*/          Material de cada semestre (solo en local, no se publica)
└── Otros/
    ├── propios/             Trabajos propios
    │   ├── matematicas/     Cálculo fraccionario, integración
    │   └── biblia/          Génesis, Mateo
    ├── matematicas/         ┐
    ├── computacion/         │
    ├── economia/            │ Resúmenes de materia en formato de libro,
    ├── finanzas/            │ uno por carpeta: <materia>/resumen_<materia>.pdf
    └── neurociencia/        ┘
```

## Cursos de la UCR

| Archivo | Contenido |
|---|---|
| [resumen_CA0203.pdf](UCR/resumen_CA0203.pdf) | Curso CA0203 |
| [resumen_CA0305.pdf](UCR/resumen_CA0305.pdf) | Curso CA0305 |
| [resumen_CA0721_CA0821_CA0303.pdf](UCR/resumen_CA0721_CA0821_CA0303.pdf) | Cursos CA0721, CA0821 y CA0303 |
| [resumen_numerico.pdf](UCR/resumen_numerico.pdf) | Análisis numérico |
| [resumen_valoracion.pdf](UCR/resumen_valoracion.pdf) | Valoración |

## Trabajos propios

| Tema | Archivo |
|---|---|
| Cálculo fraccionario | [calculofracionario.pdf](Otros/propios/matematicas/calculofracionario.pdf) |
| Integración | [integracion.pdf](Otros/propios/matematicas/integracion.pdf) |
| Génesis | [Genesis.pdf](Otros/propios/biblia/Genesis.pdf) |
| Mateo | [Mateo.pdf](Otros/propios/biblia/Mateo.pdf) |

## Resúmenes de materia

Cada resumen combina dos o más libros de referencia en un solo documento. Las definiciones, teoremas,
proposiciones y modelos aparecen en recuadros, con las fórmulas principales destacadas, y cada recuadro indica el
libro y la sección de procedencia. Cada resumen se elabora primero con los enunciados únicamente; después se añade
la demostración de cada resultado, siguiendo la de los libros fuente.

La columna «Demostraciones» indica si esa segunda etapa ya está hecha.

### Matemáticas

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Cálculo](Otros/matematicas/calculo/resumen_calculo.pdf) | Apostol, *Calculus* I y II | 121 | Sí |
| [Álgebra lineal](Otros/matematicas/algebra_lineal/resumen_algebra_lineal.pdf) | Axler · Hoffman–Kunze | 84 | Sí |
| [Lógica y teoría de conjuntos](Otros/matematicas/logica_conjuntos/resumen_logica_conjuntos.pdf) | Halmos · Ciesielski · Bilaniuk | 98 | Sí |
| [Análisis real](Otros/matematicas/analisis_real/resumen_analisis_real.pdf) | Rudin · Bartle–Sherbert | 111 | Sí |
| [Análisis complejo](Otros/matematicas/analisis_complejo/resumen_analisis_complejo.pdf) | Stein–Shakarchi · Beck et al. | 113 | Sí |
| [Álgebra abstracta](Otros/matematicas/algebra_abstracta/resumen_algebra_abstracta.pdf) | Lovett · Lang | 156 | Sí |
| [Teoría de categorías](Otros/matematicas/teoria_categorias/resumen_teoria_categorias.pdf) | Riehl · Leinster | 78 | Sí |
| [Teoría de números](Otros/matematicas/teoria_numeros/resumen_teoria_numeros.pdf) | Apostol · Milne | 130 | Sí |
| [Ecuaciones diferenciales ordinarias](Otros/matematicas/ecuaciones_diferenciales_ordinarias/resumen_ecuaciones_diferenciales_ordinarias.pdf) | Arnold · Teschl | 124 | Sí |
| [Geometría euclidiana y proyectiva](Otros/matematicas/geometria_euclidiana_proyectiva/resumen_geometria_euclidiana_proyectiva.pdf) | Baragar · Petrunin | 103 | Sí |
| [Combinatoria](Otros/matematicas/combinatoria/resumen_combinatoria.pdf) | Wilf · Lovász–Pelikán–Vesztergombi | 78 | Sí |
| [Teoría de grafos](Otros/matematicas/teoria_grafos/resumen_teoria_grafos.pdf) | Diestel · Sudakov | 131 | Sí |
| [Topología general](Otros/matematicas/topologia_general/resumen_topologia_general.pdf) | Morris · Karia | 140 | Sí |
| [Optimización convexa](Otros/matematicas/optimizacion_convexa/resumen_optimizacion_convexa.pdf) | Boyd–Vandenberghe · Bubeck | 109 | Sí |
| [Teoría de la medida](Otros/matematicas/teoria_medida/resumen_teoria_medida.pdf) | Axler · Tao | 135 | Sí |
| [Probabilidad](Otros/matematicas/probabilidad/resumen_probabilidad.pdf) | Billingsley · Athreya–Lahiri | 125 | Sí |
| [Estadística matemática](Otros/matematicas/estadistica_matematica/resumen_estadistica_matematica.pdf) | Shao · Lehmann–Casella | 96 | Sí |
| [Teoría de representaciones](Otros/matematicas/teoria_representaciones/resumen_teoria_representaciones.pdf) | Baker · Taylor | 54 | Sí |
| [Análisis numérico](Otros/matematicas/analisis_numerico/resumen_analisis_numerico.pdf) | Philip I · Philip II | 70 | Sí |
| [Teoría analítica de números](Otros/matematicas/teoria_analitica_numeros/resumen_teoria_analitica_numeros.pdf) | Apostol · Kedlaya | 90 | Sí |
| [Variedades y geometría riemanniana](Otros/matematicas/variedades_geometria_riemanniana/resumen_variedades_geometria_riemanniana.pdf) | Burns–Gidea · Gudmundsson | 106 | Sí |
| [Criptografía matemática](Otros/matematicas/criptografia_matematica/resumen_criptografia_matematica.pdf) | Galbraith · Washington | 155 | Sí |
| [Análisis funcional](Otros/matematicas/analisis_funcional/resumen_analisis_funcional.pdf) | Stein–Shakarchi · Shalit | 96 | Sí |
| [Análisis de Fourier](Otros/matematicas/analisis_fourier/resumen_analisis_fourier.pdf) | Stein–Shakarchi · Grafakos | 113 | Sí |
| [Ecuaciones en derivadas parciales](Otros/matematicas/ecuaciones_derivadas_parciales/resumen_ecuaciones_derivadas_parciales.pdf) | Jost · Borthwick | 104 | Sí |
| [Topología diferencial](Otros/matematicas/topologia_diferencial/resumen_topologia_diferencial.pdf) | Shastri · Gurrin-Smith–Jeffrey | 77 | Sí |
| [Geometría diferencial](Otros/matematicas/geometria_diferencial/resumen_geometria_diferencial.pdf) | Lovett · Gallier–Quaintance | 122 | Sí |
| [Topología algebraica](Otros/matematicas/topologia_algebraica/resumen_topologia_algebraica.pdf) | Hatcher · Shastri | 122 | Sí |
| [Cálculo estocástico](Otros/matematicas/calculo_estocastico/resumen_calculo_estocastico.pdf) | Le Gall · Shreve | 103 | Sí |
| [Mecánica cuántica](Otros/matematicas/mecanica_cuantica/resumen_mecanica_cuantica.pdf) | Hall · Tong | 167 | Sí |

### Computación

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Criptografía](Otros/computacion/criptografia/resumen_criptografia.pdf) | Boneh–Shoup · Goldwasser–Bellare | 142 | Sí |
| [Inteligencia artificial](Otros/computacion/inteligencia_artificial/resumen_inteligencia_artificial.pdf) | Prince · Zhang et al. · Aggarwal · Murphy | 215 | Pendientes |

### Economía y finanzas

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Teoría de juegos y diseño de mecanismos](Otros/economia/teoria_juegos/resumen_teoria_juegos.pdf) | Karlin–Peres · Nisan et al. | 183 | Sí |
| [Finanzas cuantitativas](Otros/finanzas/finanzas_cuantitativas/resumen_finanzas_cuantitativas.pdf) | Hull · Karatzas–Shreve | 158 | Sí |

### Neurociencia

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Neurociencia computacional](Otros/neurociencia/neurociencia_computacional/resumen_neurociencia_computacional.pdf) | Izhikevich · Gerstner et al. | 142 | Sí |

**En preparación:** computación cuántica, neurociencia general, microeconomía 1, macroeconomía 1, cálculo en varias variables, mecánica clásica, relatividad general y mecánica estadística.

## Funcionamiento

1. **Redacción.** Cada resumen se escribe en LaTeX: un archivo principal `resumen_<materia>.tex` y un archivo por
   capítulo en `capitulos/`, todos con una plantilla común en formato de libro.
2. **Compilación.** Se compila con LuaLaTeX y Biber, y se verifica que no queden errores.
3. **Publicación.** Solo se publican los archivos de lectura: el PDF y la bibliografía. Los `.tex`, los archivos
   auxiliares de LaTeX y el material de semestre (`UCR/semestre_*`) permanecen en local.
4. **Actualización.** Cuando se añaden las demostraciones a un resumen, se vuelve a compilar y se publica el PDF
   nuevo, junto con la actualización de este README.

### Mensajes de commit

Los commits siguen [Conventional Commits](https://www.conventionalcommits.org/es/), en español:

| Tipo | Uso |
|---|---|
| `feat:` | Resumen nuevo |
| `docs:` | Demostraciones o contenido añadido a un resumen; README |
| `fix:` | Corrección de enunciados o de errores de compilación |
| `chore:` | Reorganización de carpetas, `.gitignore`, eliminación de archivos |

### Autoría

Los resúmenes de materia de `Otros/` (matemáticas, computación, economía, finanzas y neurociencia) se elaboraron con
Claude (Anthropic), y sus commits lo registran como coautor; cada una de esas carpetas incluye un README que lo
indica. Los contenidos de `UCR/` y de `Otros/propios/` son propios.
