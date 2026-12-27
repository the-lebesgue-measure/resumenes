# Resúmenes

El repositorio reúne tres grupos de documentos en LaTeX: los resúmenes de los cursos de la Universidad de
Costa Rica (UCR), los trabajos propios y una serie de resúmenes de materia en formato de libro
(matemáticas, computación, economía, finanzas, neurociencia, física y filosofía).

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
    │   └── biblia/          Antiguo y Nuevo Testamento
    ├── matematicas/         ┐
    ├── computacion/         │
    ├── economia/            │ Resúmenes de materia en formato de libro,
    ├── finanzas/            │ uno por carpeta: <materia>/resumen_<materia>.pdf
    ├── neurociencia/        │
    ├── fisica/              │
    └── filosofia/           ┘
```

## Cursos de la UCR

| Archivo | Contenido | Elaboración |
|---|---|---|
| [resumen_CA0203.pdf](UCR/resumen_CA0203.pdf) | Curso CA0203: Teoría del interés | Propio |
| [resumen_CA0306.pdf](UCR/resumen_CA0306.pdf) | Curso CA0306: Contingencias de vida | Propio |
| [resumen_CA0721_CA0821_CA0303.pdf](UCR/resumen_CA0721_CA0821_CA0303.pdf) | Cursos CA0721, CA0821 y CA0303: Probabilidad, Procesos estocásticos y Estadística actuarial I | Propio |
| [resumen_CA0308.pdf](UCR/resumen_CA0308.pdf) | Curso CA0308: Valoración de instrumentos financieros I | Propio |
| [resumen_CA0411.pdf](UCR/resumen_CA0411.pdf) | Curso CA0411: Análisis de datos I | **Hecho con IA (Claude)** |
| [resumen_CA0413_CA0416.pdf](UCR/resumen_CA0413_CA0416.pdf) | Cursos CA0413 y CA0416: Seguros de no vida I y II | **Hecho con IA (Claude)** |
| [resumen_CA0414.pdf](UCR/resumen_CA0414.pdf) | Curso CA0414: Modelos lineales y de sobrevivencia | **Hecho con IA (Claude)** |
| [resumen_CA0415.pdf](UCR/resumen_CA0415.pdf) | Curso CA0415: Series de tiempo | **Hecho con IA (Claude)** |
| [resumen_MA0501.pdf](UCR/resumen_MA0501.pdf) | Curso MA0501: Análisis numérico I | Propio |

Los resúmenes de CA0411, CA0413–CA0416, CA0414 y CA0415 siguen el temario de la carta al estudiante de cada curso y
el formato de los resúmenes de materia: combinan varios libros, indican la fuente de cada enunciado e incluyen las
demostraciones. Su bibliografía está en `UCR/<sigla>/referencias.bib`.

## Trabajos propios

| Tema | Archivo | Elaboración |
|---|---|---|
| Cálculo fraccionario | [calculofracionario.pdf](Otros/propios/matematicas/calculofracionario.pdf) | Propio |
| Integración | [integracion.pdf](Otros/propios/matematicas/integracion.pdf) | Propio |
| Antiguo Testamento completo (los 39 libros en un tomo) | [AntiguoTestamento.pdf](Otros/propios/biblia/Antiguo%20Testamento/AntiguoTestamento.pdf) | Propio |
| Génesis | [Genesis.pdf](Otros/propios/biblia/Antiguo%20Testamento/Genesis.pdf) | Propio |
| Éxodo | [Exodo.pdf](Otros/propios/biblia/Antiguo%20Testamento/Exodo.pdf) | Propio |
| Levítico | [Levitico.pdf](Otros/propios/biblia/Antiguo%20Testamento/Levitico.pdf) | Propio |
| Números | [Numeros.pdf](Otros/propios/biblia/Antiguo%20Testamento/Numeros.pdf) | Propio |
| Deuteronomio | [Deuteronomio.pdf](Otros/propios/biblia/Antiguo%20Testamento/Deuteronomio.pdf) | Propio |
| Josué | [Josue.pdf](Otros/propios/biblia/Antiguo%20Testamento/Josue.pdf) | Propio |
| Jueces | [Jueces.pdf](Otros/propios/biblia/Antiguo%20Testamento/Jueces.pdf) | Propio |
| Rut | [Rut.pdf](Otros/propios/biblia/Antiguo%20Testamento/Rut.pdf) | Propio |
| 1 Samuel | [1Samuel.pdf](Otros/propios/biblia/Antiguo%20Testamento/1Samuel.pdf) | Propio |
| 2 Samuel | [2Samuel.pdf](Otros/propios/biblia/Antiguo%20Testamento/2Samuel.pdf) | Propio |
| 1 Reyes | [1Reyes.pdf](Otros/propios/biblia/Antiguo%20Testamento/1Reyes.pdf) | Propio |
| 2 Reyes | [2Reyes.pdf](Otros/propios/biblia/Antiguo%20Testamento/2Reyes.pdf) | Propio |
| 1 Crónicas | [1Cronicas.pdf](Otros/propios/biblia/Antiguo%20Testamento/1Cronicas.pdf) | Propio |
| 2 Crónicas | [2Cronicas.pdf](Otros/propios/biblia/Antiguo%20Testamento/2Cronicas.pdf) | Propio |
| Esdras | [Esdras.pdf](Otros/propios/biblia/Antiguo%20Testamento/Esdras.pdf) | Propio |
| Nehemías | [Nehemias.pdf](Otros/propios/biblia/Antiguo%20Testamento/Nehemias.pdf) | Propio |
| Ester | [Ester.pdf](Otros/propios/biblia/Antiguo%20Testamento/Ester.pdf) | Propio |
| Job | [Job.pdf](Otros/propios/biblia/Antiguo%20Testamento/Job.pdf) | Propio |
| Salmos | [Salmos.pdf](Otros/propios/biblia/Antiguo%20Testamento/Salmos.pdf) | Propio |
| Proverbios | [Proverbios.pdf](Otros/propios/biblia/Antiguo%20Testamento/Proverbios.pdf) | Propio |
| Eclesiastés | [Eclesiastes.pdf](Otros/propios/biblia/Antiguo%20Testamento/Eclesiastes.pdf) | Propio |
| Cantares | [Cantares.pdf](Otros/propios/biblia/Antiguo%20Testamento/Cantares.pdf) | Propio |
| Isaías | [Isaias.pdf](Otros/propios/biblia/Antiguo%20Testamento/Isaias.pdf) | Propio |
| Jeremías | [Jeremias.pdf](Otros/propios/biblia/Antiguo%20Testamento/Jeremias.pdf) | Propio |
| Lamentaciones | [Lamentaciones.pdf](Otros/propios/biblia/Antiguo%20Testamento/Lamentaciones.pdf) | Propio |
| Ezequiel | [Ezequiel.pdf](Otros/propios/biblia/Antiguo%20Testamento/Ezequiel.pdf) | Propio |
| Daniel | [Daniel.pdf](Otros/propios/biblia/Antiguo%20Testamento/Daniel.pdf) | Propio |
| Oseas | [Oseas.pdf](Otros/propios/biblia/Antiguo%20Testamento/Oseas.pdf) | Propio |
| Joel | [Joel.pdf](Otros/propios/biblia/Antiguo%20Testamento/Joel.pdf) | Propio |
| Amós | [Amos.pdf](Otros/propios/biblia/Antiguo%20Testamento/Amos.pdf) | Propio |
| Abdías | [Abdias.pdf](Otros/propios/biblia/Antiguo%20Testamento/Abdias.pdf) | Propio |
| Jonás | [Jonas.pdf](Otros/propios/biblia/Antiguo%20Testamento/Jonas.pdf) | Propio |
| Miqueas | [Miqueas.pdf](Otros/propios/biblia/Antiguo%20Testamento/Miqueas.pdf) | Propio |
| Nahúm | [Nahum.pdf](Otros/propios/biblia/Antiguo%20Testamento/Nahum.pdf) | Propio |
| Habacuc | [Habacuc.pdf](Otros/propios/biblia/Antiguo%20Testamento/Habacuc.pdf) | Propio |
| Sofonías | [Sofonias.pdf](Otros/propios/biblia/Antiguo%20Testamento/Sofonias.pdf) | Propio |
| Hageo | [Hageo.pdf](Otros/propios/biblia/Antiguo%20Testamento/Hageo.pdf) | Propio |
| Zacarías | [Zacarias.pdf](Otros/propios/biblia/Antiguo%20Testamento/Zacarias.pdf) | Propio |
| Malaquías | [Malaquias.pdf](Otros/propios/biblia/Antiguo%20Testamento/Malaquias.pdf) | Propio |
| Nuevo Testamento completo (los 27 libros en un tomo) | [NuevoTestamento.pdf](Otros/propios/biblia/Nuevo%20Testamento/NuevoTestamento.pdf) | Propio |
| Mateo | [Mateo.pdf](Otros/propios/biblia/Nuevo%20Testamento/Mateo.pdf) | Propio |
| Marcos | [Marcos.pdf](Otros/propios/biblia/Nuevo%20Testamento/Marcos.pdf) | Propio |
| Lucas | [Lucas.pdf](Otros/propios/biblia/Nuevo%20Testamento/Lucas.pdf) | Propio |
| Juan | [Juan.pdf](Otros/propios/biblia/Nuevo%20Testamento/Juan.pdf) | Propio |
| Hechos de los Apóstoles | [Hechos.pdf](Otros/propios/biblia/Nuevo%20Testamento/Hechos.pdf) | Propio |
| Romanos | [Romanos.pdf](Otros/propios/biblia/Nuevo%20Testamento/Romanos.pdf) | Propio |
| 1 Corintios | [1Corintios.pdf](Otros/propios/biblia/Nuevo%20Testamento/1Corintios.pdf) | Propio |
| 2 Corintios | [2Corintios.pdf](Otros/propios/biblia/Nuevo%20Testamento/2Corintios.pdf) | Propio |
| Gálatas | [Galatas.pdf](Otros/propios/biblia/Nuevo%20Testamento/Galatas.pdf) | Propio |
| Efesios | [Efesios.pdf](Otros/propios/biblia/Nuevo%20Testamento/Efesios.pdf) | Propio |
| Filipenses | [Filipenses.pdf](Otros/propios/biblia/Nuevo%20Testamento/Filipenses.pdf) | Propio |
| Colosenses | [Colosenses.pdf](Otros/propios/biblia/Nuevo%20Testamento/Colosenses.pdf) | Propio |
| 1 Tesalonicenses | [1Tesalonicenses.pdf](Otros/propios/biblia/Nuevo%20Testamento/1Tesalonicenses.pdf) | Propio |
| 2 Tesalonicenses | [2Tesalonicenses.pdf](Otros/propios/biblia/Nuevo%20Testamento/2Tesalonicenses.pdf) | Propio |
| 1 Timoteo | [1Timoteo.pdf](Otros/propios/biblia/Nuevo%20Testamento/1Timoteo.pdf) | Propio |
| 2 Timoteo | [2Timoteo.pdf](Otros/propios/biblia/Nuevo%20Testamento/2Timoteo.pdf) | Propio |
| Tito | [Tito.pdf](Otros/propios/biblia/Nuevo%20Testamento/Tito.pdf) | Propio |
| Filemón | [Filemon.pdf](Otros/propios/biblia/Nuevo%20Testamento/Filemon.pdf) | Propio |
| Hebreos | [Hebreos.pdf](Otros/propios/biblia/Nuevo%20Testamento/Hebreos.pdf) | Propio |
| Santiago | [Santiago.pdf](Otros/propios/biblia/Nuevo%20Testamento/Santiago.pdf) | Propio |
| 1 Pedro | [1Pedro.pdf](Otros/propios/biblia/Nuevo%20Testamento/1Pedro.pdf) | Propio |
| 2 Pedro | [2Pedro.pdf](Otros/propios/biblia/Nuevo%20Testamento/2Pedro.pdf) | Propio |
| 1 Juan | [1Juan.pdf](Otros/propios/biblia/Nuevo%20Testamento/1Juan.pdf) | Propio |
| 2 Juan | [2Juan.pdf](Otros/propios/biblia/Nuevo%20Testamento/2Juan.pdf) | Propio |
| 3 Juan | [3Juan.pdf](Otros/propios/biblia/Nuevo%20Testamento/3Juan.pdf) | Propio |
| Judas | [Judas.pdf](Otros/propios/biblia/Nuevo%20Testamento/Judas.pdf) | Propio |
| Apocalipsis | [Apocalipsis.pdf](Otros/propios/biblia/Nuevo%20Testamento/Apocalipsis.pdf) | Propio |

Los libros del Antiguo Testamento usan el texto en español de la Reina-Valera 1909 (dominio público) y el texto hebreo
del Códice de Leningrado (WLC) de [Open Scriptures Hebrew Bible](https://github.com/openscriptures/morphhb) (CC BY 4.0).

Los libros del Nuevo Testamento usan el texto en español de la Reina-Valera 1909 (dominio público) y el texto griego
SBLGNT (© 2010 Society of Biblical Literature y Logos Bible Software).

**Aviso:** en los libros del Nuevo Testamento, el texto de estas fuentes se copió y pegó en LaTeX con IA (Claude, de
Anthropic). En Mateo, esto se aplica solo al texto en español. En los demás libros, los títulos y las traducciones
palabra por palabra también se generaron con Claude, salvo en el capítulo 1 de Marcos.

En los libros del Antiguo Testamento, el texto de las fuentes también se pegó en LaTeX con Claude, y los títulos y las
traducciones palabra por palabra se generaron con Claude, salvo en los capítulos 1 a 10 de Génesis. Estas traducciones
solo se revisaron por muestreo.

## Resúmenes de materia

**Todos los resúmenes de esta sección (matemáticas, computación, economía, finanzas, neurociencia, física y
filosofía) fueron hechos con IA (Claude, de Anthropic).**

Cada resumen combina dos o más libros de referencia en un solo documento. Las definiciones, teoremas,
proposiciones y modelos aparecen en recuadros, con las fórmulas principales destacadas, y cada recuadro indica el
libro y la sección de procedencia. Cada resumen se elabora primero con los enunciados únicamente; después se añade
la demostración de cada resultado, siguiendo la de los libros fuente.

La columna «Demostraciones» indica si esa segunda etapa ya está hecha.

### Matemáticas

Ordenadas de menor a mayor dificultad.

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Cálculo](Otros/matematicas/calculo/resumen_calculo.pdf) | Apostol, *Calculus* I y II · Faris | 131 | Sí |
| [Álgebra lineal](Otros/matematicas/algebra_lineal/resumen_algebra_lineal.pdf) | Axler · Hoffman–Kunze · Horn–Johnson | 90 | Sí |
| [Análisis real](Otros/matematicas/analisis_real/resumen_analisis_real.pdf) | Rudin · Bartle–Sherbert · Kharazishvili | 120 | Sí |
| [Combinatoria](Otros/matematicas/combinatoria/resumen_combinatoria.pdf) | Wilf · Lovász–Pelikán–Vesztergombi · Pikhurko | 88 | Sí |
| [Análisis numérico](Otros/matematicas/analisis_numerico/resumen_analisis_numerico.pdf) | Philip I · Philip II · Süli | 75 | Sí |
| [Topología general](Otros/matematicas/topologia_general/resumen_topologia_general.pdf) | Morris · Karia · Friedl | 145 | Sí |
| [Geometría euclidiana y proyectiva](Otros/matematicas/geometria_euclidiana_proyectiva/resumen_geometria_euclidiana_proyectiva.pdf) | Baragar · Petrunin · Goldman | 110 | Sí |
| [Ecuaciones diferenciales ordinarias](Otros/matematicas/ecuaciones_diferenciales_ordinarias/resumen_ecuaciones_diferenciales_ordinarias.pdf) | Arnold · Teschl · Kuehn | 131 | Sí |
| [Teoría de grafos](Otros/matematicas/teoria_grafos/resumen_teoria_grafos.pdf) | Diestel · Sudakov · Nachmias | 138 | Sí |
| [Ciencia de redes](Otros/matematicas/ciencia_redes/resumen_ciencia_redes.pdf) | Barabási · Easley–Kleinberg · Newman | 148 | Parcial |
| [Optimización convexa](Otros/matematicas/optimizacion_convexa/resumen_optimizacion_convexa.pdf) | Boyd–Vandenberghe · Bubeck · Güler | 114 | Sí |
| [Análisis complejo](Otros/matematicas/analisis_complejo/resumen_analisis_complejo.pdf) | Stein–Shakarchi · Beck et al. · McMullen | 118 | Sí |
| [Álgebra abstracta](Otros/matematicas/algebra_abstracta/resumen_algebra_abstracta.pdf) | Lovett · Lang · Ford | 160 | Sí |
| [Cálculo fraccionario](Otros/matematicas/calculo_fraccionario/resumen_calculo_fraccionario.pdf) | Diethelm · Balachandran · Gorenflo–Mainardi · Di Nezza et al. · Kwaśnicki | 141 | Sí |
| [Lógica y teoría de conjuntos](Otros/matematicas/logica_conjuntos/resumen_logica_conjuntos.pdf) | Halmos · Ciesielski · Bilaniuk · Bartoszyński–Judah | 103 | Sí |
| [Criptografía matemática](Otros/matematicas/criptografia_matematica/resumen_criptografia_matematica.pdf) | Galbraith · Washington · Pass–shelat | 167 | Sí |
| [Estadística matemática](Otros/matematicas/estadistica_matematica/resumen_estadistica_matematica.pdf) | Shao · Lehmann–Casella · Polyanskiy–Wu · Gelman et al. · Wakefield · Brockwell–Davis · Cryer–Chan · Härdle–Simar · Vershynin · Hernán–Robins · Shi–Choi · Zhou · Murray–Rice · Panaretos–Zemel · Dwork–Roth | 193 | Sí |
| [Teoría de la información](Otros/matematicas/teoria_informacion/resumen_teoria_informacion.pdf) | Polyanskiy–Wu · Gray · Guruswami–Rudra–Sudan | 38 | Sí |
| [Teoría de la medida](Otros/matematicas/teoria_medida/resumen_teoria_medida.pdf) | Axler · Tao · Stein–Shakarchi | 141 | Sí |
| [Topología diferencial](Otros/matematicas/topologia_diferencial/resumen_topologia_diferencial.pdf) | Shastri · Gurrin-Smith–Jeffrey · Cohen | 81 | Sí |
| [Probabilidad](Otros/matematicas/probabilidad/resumen_probabilidad.pdf) | Billingsley · Athreya–Lahiri · Kallenberg | 131 | Sí |
| [Procesos estocásticos](Otros/matematicas/procesos_estocasticos/resumen_procesos_estocasticos.pdf) | Privault · Liao · Beichelt–Fatti · Higham · Särkkä–Svensson · Nachmias · Del Moral–Penev · Korosteleva · Micheas | 100 | Sí |
| [Sistemas dinámicos y teoría ergódica](Otros/matematicas/sistemas_dinamicos_teoria_ergodica/resumen_sistemas_dinamicos_teoria_ergodica.pdf) | Kuehn · Dajani–Kalle · Calegari | 117 | Sí |
| [Teoría de representaciones](Otros/matematicas/teoria_representaciones/resumen_teoria_representaciones.pdf) | Baker · Taylor · Petrov | 62 | Sí |
| [Análisis de Fourier](Otros/matematicas/analisis_fourier/resumen_analisis_fourier.pdf) | Stein–Shakarchi · Grafakos · Taylor | 118 | Sí |
| [Variedades y geometría riemanniana](Otros/matematicas/variedades_geometria_riemanniana/resumen_variedades_geometria_riemanniana.pdf) | Burns–Gidea · Gudmundsson · Albin | 111 | Sí |
| [Geometría diferencial](Otros/matematicas/geometria_diferencial/resumen_geometria_diferencial.pdf) | Lovett · Gallier–Quaintance I y II | 126 | Sí |
| [Ecuaciones en derivadas parciales](Otros/matematicas/ecuaciones_derivadas_parciales/resumen_ecuaciones_derivadas_parciales.pdf) | Jost · Borthwick · Velichkov | 109 | Sí |
| [Cálculo estocástico](Otros/matematicas/calculo_estocastico/resumen_calculo_estocastico.pdf) | Le Gall · Shreve · Bourgade | 109 | Sí |
| [Análisis funcional](Otros/matematicas/analisis_funcional/resumen_analisis_funcional.pdf) | Stein–Shakarchi · Shalit · Roe | 102 | Sí |
| [Teoría de categorías](Otros/matematicas/teoria_categorias/resumen_teoria_categorias.pdf) | Riehl · Leinster · Loregian | 82 | Sí |
| [Teoría analítica de números](Otros/matematicas/teoria_analitica_numeros/resumen_teoria_analitica_numeros.pdf) | Apostol · Kedlaya · Tao | 94 | Sí |
| [Topología algebraica](Otros/matematicas/topologia_algebraica/resumen_topologia_algebraica.pdf) | Hatcher · Shastri · Hatcher (*Vector Bundles and K-Theory*) | 127 | Sí |
| [Teoría de números](Otros/matematicas/teoria_numeros/resumen_teoria_numeros.pdf) | Apostol · Milne · Szamuely | 135 | Sí |
| [Geometría algebraica](Otros/matematicas/geometria_algebraica/resumen_geometria_algebraica.pdf) | Clader–Ross · *The Stacks Project* (cap. 26) · Conrad | 143 | Sí |

### Computación

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Algoritmos y estructuras de datos](Otros/computacion/algoritmos_estructuras_datos/resumen_algoritmos_estructuras_datos.pdf) | Erickson · Wirth | 73 | Sí |
| [C++ I: el lenguaje](Otros/computacion/cpp/cpp_lenguaje/resumen_cpp_lenguaje.pdf) | Eijkhout · Duffy · Stephens et al. · Stroustrup–Sutter | 49 | Sí |
| [C++ II: la biblioteca estándar](Otros/computacion/cpp/cpp_biblioteca/resumen_cpp_biblioteca.pdf) | Eijkhout · Duffy · Stephens et al. · Stroustrup–Sutter | 36 | Sí |
| [C++ III: programación genérica y diseño](Otros/computacion/cpp/cpp_diseno/resumen_cpp_diseno.pdf) | Stepanov–McJones · Alexandrescu · Gamma et al. · Joshi · Duffy | 30 | Sí |
| [C++ IV: rendimiento, numérica y paralelismo](Otros/computacion/cpp/cpp_rendimiento/resumen_cpp_rendimiento.pdf) | Eijkhout · Fog · Duffy | 29 | Sí |
| [Computación e información cuántica](Otros/computacion/computacion_cuantica/resumen_computacion_cuantica.pdf) | de Wolf · Preskill · Watrous | 130 | Sí |
| [Criptografía](Otros/computacion/criptografia/resumen_criptografia.pdf) | Boneh–Shoup · Goldwasser–Bellare · Barak | 164 | Sí |
| [Inteligencia artificial](Otros/computacion/inteligencia_artificial/resumen_inteligencia_artificial.pdf) | Prince · Zhang et al. · Aggarwal · Murphy | 249 | Sí |
| [Estructuras de la inteligencia artificial](Otros/computacion/estructuras_ia/resumen_estructuras_ia.pdf) | Prince · Bronstein et al. · Zhang et al. · Murphy · Roberts–Yaida · Sutton–Barto · Bertsekas · Jurafsky–Martin · Zong et al. · Chen–Takamura · Schulz–Bauckhage · Bach | 54 | Sí |
| [Redes de computadoras](Otros/computacion/redes/resumen_redes.pdf) | Peterson–Davie · Dordal | 37 | En curso (capítulos 1 a 3 de 12) |

### Economía y finanzas

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Microeconomía](Otros/economia/microeconomia/resumen_microeconomia.pdf) | Rubinstein · Ok · Varian · Pindyck–Rubinfeld · Miller · Nachbar · Echenique · Border · Stole · Osborne–Rubinstein | 148 | Sí |
| [Macroeconomía](Otros/economia/macroeconomia/resumen_macroeconomia.pdf) | Mankiw (*Macroeconomía* y *Principios*) · Ok · Cochrane · Hasanov et al. · Bertsekas · Liberzon · Sargent–Stachurski · Campante et al. · Açıkgöz · Werning (MIT OCW) | 217 | Sí |
| [Teoría de juegos y diseño de mecanismos](Otros/economia/teoria_juegos/resumen_teoria_juegos.pdf) | Karlin–Peres · Nisan et al. · Robinson–Goforth · Yildiz · Echenique | 213 | Sí |
| [Finanzas cuantitativas](Otros/finanzas/finanzas_cuantitativas/resumen_finanzas_cuantitativas.pdf) | Hull · Karatzas–Shreve · Di Nunno–Øksendal | 162 | Sí |

### Neurociencia

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Neurociencia general](Otros/neurociencia/neurociencia_general/resumen_neurociencia_general.pdf) | Henley · Hedges · Brain Facts | 133 | Sí |
| [Neurociencia computacional](Otros/neurociencia/neurociencia_computacional/resumen_neurociencia_computacional.pdf) | Izhikevich · Gerstner et al. · Deco–Kringelbach | 145 | Sí |

En Neurociencia general las demostraciones son justificaciones: el experimento, el mecanismo o el cálculo en que los
libros apoyan cada resultado.

### Física

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Relatividad general](Otros/fisica/relatividad_general/resumen_relatividad_general.pdf) | Reall · Carroll · Gourgoulhon · Choquet-Bruhat | 86 | Sí |
| [Mecánica clásica](Otros/fisica/mecanica_clasica/resumen_mecanica_clasica.pdf) | Seri · Tong · Wunsch · Usher · Chenciner · Pöschel | 74 | Sí |
| [Mecánica cuántica](Otros/matematicas/mecanica_cuantica/resumen_mecanica_cuantica.pdf) | Hall · Tong · Landsman | 172 | Sí |
| [Teoría cuántica de campos](Otros/fisica/teoria_cuantica_campos/resumen_teoria_cuantica_campos.pdf) | Tong · van Baal · Aitchison–Hey | 77 | Sí |
| [Cosmología](Otros/fisica/cosmologia/resumen_cosmologia.pdf) | Tong · Baumann · Wright · Fraknoi–Morrison–Wolff · Laine–Procacci | 144 | Parcial (deducciones) |
| [Electromagnetismo](Otros/fisica/electromagnetismo/resumen_electromagnetismo.pdf) | Tong · Likharev · Feynman–Leighton–Sands | 15 | En curso (capítulos 1 y 2 de 12) |
| [Mecánica estadística y termodinámica](Otros/fisica/mecanica_estadistica/resumen_mecanica_estadistica.pdf) | Tong · Arovas · Wilde · Planck | 24 | En curso (capítulos 1 y 2 de 12) |

### Filosofía

| Materia | Obras | Págs. | Estado |
|---|---|--:|:-:|
| [Ética y filosofía política](Otros/filosofia/etica_filosofia_politica/resumen_etica_filosofia_politica.pdf) | Aristóteles, *Ética a Nicómaco* (salvo el libro IV) · Kant, *Fundamentación de la metafísica de las costumbres* · Mill, *El utilitarismo* · Moore, *Principia Ethica* (selección) · Cohen, Sen y Nussbaum, en *The Quality of Life* (selección) · Rawls, Nozick y MacIntyre (por artículos de enciclopedia) | 62 | Completo |

En filosofía no hay demostraciones: cada tesis se presenta con sus argumentos, de las premisas a la conclusión, y con
las objeciones y respuestas que da la obra.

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

### Autoría y uso de IA

| Contenido | Elaboración |
|---|---|
| `Otros/matematicas/`, `Otros/computacion/`, `Otros/economia/`, `Otros/finanzas/`, `Otros/neurociencia/`, `Otros/fisica/` y `Otros/filosofia/` (todos los resúmenes) | Hecho con IA (Claude) |
| `UCR/`: CA0411, CA0413–CA0416, CA0414 y CA0415 | Hecho con IA (Claude) |
| `UCR/`: CA0203, CA0306, CA0308, CA0721–CA0821–CA0303 y MA0501 | Propio |
| `Otros/propios/`: Integración, Antiguo Testamento y Nuevo Testamento | Propio (en el Antiguo y el Nuevo Testamento, texto de las fuentes pegado con Claude; títulos y traducciones palabra por palabra generados con Claude, salvo en Génesis 1–10, Mateo y Marcos 1) |

Cada carpeta de materia de `Otros/` incluye un README que lo indica. No todos los commits de estos resúmenes registran
a Claude (Anthropic) como coautor; la referencia es esta tabla.
