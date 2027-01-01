# Resúmenes académicos

Resúmenes de materia en español, en formato de libro (matemáticas, computación, economía, finanzas, neurociencia, física,
química, biología, filosofía y derecho).

Los resúmenes de los cursos de la Universidad de Costa Rica están en
[resumenes_ucr](https://github.com/the-lebesgue-measure/resumenes_ucr), y el Antiguo y el Nuevo Testamento, en
[estudios_biblicos](https://github.com/the-lebesgue-measure/estudios_biblicos).

Se publican únicamente los PDF compilados, las bibliografías (`.bib`) y los archivos README. Los fuentes
`.tex` y los archivos auxiliares de LaTeX se mantienen en local y están excluidos mediante `.gitignore`.

## Organización

```
resumenes_academicos/
├── matematicas/         ┐
├── computacion/         │
├── economia/            │
├── finanzas/            │ Resúmenes de materia en formato de libro,
├── neurociencia/        │ uno por carpeta: <materia>/resumen_<materia>.pdf
├── fisica/              │
├── quimica/             │
├── biologia/            │
├── filosofia/           │
└── derecho/             ┘
```

## Resúmenes de materia

**Todos los resúmenes de esta sección (matemáticas, computación, economía, finanzas, neurociencia, física,
química, biología, filosofía y derecho) fueron hechos con IA (Claude, de Anthropic).**

Cada resumen combina dos o más libros de referencia en un solo documento. Las definiciones, teoremas,
proposiciones y modelos aparecen en recuadros, con las fórmulas principales destacadas, y cada recuadro indica el
libro y la sección de procedencia. Cada resumen se elabora primero con los enunciados únicamente; después se añade
la demostración de cada resultado, siguiendo la de los libros fuente.

La columna «Demostraciones» indica si esa segunda etapa ya está hecha.

### Matemáticas

Ordenadas de menor a mayor dificultad.

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Cálculo](matematicas/calculo/resumen_calculo.pdf) | Apostol, *Calculus* I y II · Faris | 131 | Sí |
| [Álgebra lineal](matematicas/algebra_lineal/resumen_algebra_lineal.pdf) | Axler · Hoffman–Kunze · Horn–Johnson | 90 | Sí |
| [Análisis real](matematicas/analisis_real/resumen_analisis_real.pdf) | Rudin · Bartle–Sherbert · Kharazishvili | 120 | Sí |
| [Combinatoria](matematicas/combinatoria/resumen_combinatoria.pdf) | Wilf · Lovász–Pelikán–Vesztergombi · Pikhurko | 88 | Sí |
| [Análisis numérico](matematicas/analisis_numerico/resumen_analisis_numerico.pdf) | Philip I · Philip II · Süli | 75 | Sí |
| [Topología general](matematicas/topologia_general/resumen_topologia_general.pdf) | Morris · Karia · Friedl | 145 | Sí |
| [Geometría euclidiana y proyectiva](matematicas/geometria_euclidiana_proyectiva/resumen_geometria_euclidiana_proyectiva.pdf) | Baragar · Petrunin · Goldman | 110 | Sí |
| [Ecuaciones diferenciales ordinarias](matematicas/ecuaciones_diferenciales_ordinarias/resumen_ecuaciones_diferenciales_ordinarias.pdf) | Arnold · Teschl · Kuehn | 131 | Sí |
| [Teoría de grafos](matematicas/teoria_grafos/resumen_teoria_grafos.pdf) | Diestel · Sudakov · Nachmias | 138 | Sí |
| [Ciencia de redes](matematicas/ciencia_redes/resumen_ciencia_redes.pdf) | Barabási · Easley–Kleinberg · Newman | 151 | Parcial |
| [Optimización convexa](matematicas/optimizacion_convexa/resumen_optimizacion_convexa.pdf) | Boyd–Vandenberghe · Bubeck · Güler | 114 | Sí |
| [Análisis complejo](matematicas/analisis_complejo/resumen_analisis_complejo.pdf) | Stein–Shakarchi · Beck et al. · McMullen | 118 | Sí |
| [Álgebra abstracta](matematicas/algebra_abstracta/resumen_algebra_abstracta.pdf) | Lovett · Lang · Ford | 160 | Sí |
| [Cálculo fraccionario](matematicas/calculo_fraccionario/resumen_calculo_fraccionario.pdf) | Diethelm · Balachandran · Gorenflo–Mainardi · Di Nezza et al. · Kwaśnicki | 141 | Sí |
| [Lógica y teoría de conjuntos](matematicas/logica_conjuntos/resumen_logica_conjuntos.pdf) | Halmos · Ciesielski · Bilaniuk · Bartoszyński–Judah | 103 | Sí |
| [Criptografía matemática](matematicas/criptografia_matematica/resumen_criptografia_matematica.pdf) | Galbraith · Washington · Pass–shelat | 167 | Sí |
| [Estadística matemática](matematicas/estadistica_matematica/resumen_estadistica_matematica.pdf) | Shao · Lehmann–Casella · Polyanskiy–Wu · Gelman et al. · Wakefield · Brockwell–Davis · Cryer–Chan · Härdle–Simar · Vershynin · Hernán–Robins · Shi–Choi · Zhou · Murray–Rice · Panaretos–Zemel · Dwork–Roth | 193 | Sí |
| [Teoría de la información](matematicas/teoria_informacion/resumen_teoria_informacion.pdf) | Polyanskiy–Wu · Gray · Guruswami–Rudra–Sudan | 38 | Sí |
| [Teoría de la medida](matematicas/teoria_medida/resumen_teoria_medida.pdf) | Axler · Tao · Stein–Shakarchi | 141 | Sí |
| [Topología diferencial](matematicas/topologia_diferencial/resumen_topologia_diferencial.pdf) | Shastri · Gurrin-Smith–Jeffrey · Cohen | 81 | Sí |
| [Probabilidad](matematicas/probabilidad/resumen_probabilidad.pdf) | Billingsley · Athreya–Lahiri · Kallenberg | 131 | Sí |
| [Procesos estocásticos](matematicas/procesos_estocasticos/resumen_procesos_estocasticos.pdf) | Privault · Liao · Beichelt–Fatti · Higham · Särkkä–Svensson · Nachmias · Del Moral–Penev · Korosteleva · Micheas | 100 | Sí |
| [Sistemas dinámicos y teoría ergódica](matematicas/sistemas_dinamicos_teoria_ergodica/resumen_sistemas_dinamicos_teoria_ergodica.pdf) | Kuehn · Dajani–Kalle · Calegari | 117 | Sí |
| [Teoría de representaciones](matematicas/teoria_representaciones/resumen_teoria_representaciones.pdf) | Baker · Taylor · Petrov | 62 | Sí |
| [Análisis de Fourier](matematicas/analisis_fourier/resumen_analisis_fourier.pdf) | Stein–Shakarchi · Grafakos · Taylor | 118 | Sí |
| [Variedades y geometría riemanniana](matematicas/variedades_geometria_riemanniana/resumen_variedades_geometria_riemanniana.pdf) | Burns–Gidea · Gudmundsson · Albin | 111 | Sí |
| [Geometría diferencial](matematicas/geometria_diferencial/resumen_geometria_diferencial.pdf) | Lovett · Gallier–Quaintance I y II | 126 | Sí |
| [Ecuaciones en derivadas parciales](matematicas/ecuaciones_derivadas_parciales/resumen_ecuaciones_derivadas_parciales.pdf) | Jost · Borthwick · Velichkov | 109 | Sí |
| [Cálculo estocástico](matematicas/calculo_estocastico/resumen_calculo_estocastico.pdf) | Le Gall · Shreve · Bourgade | 109 | Sí |
| [Análisis funcional](matematicas/analisis_funcional/resumen_analisis_funcional.pdf) | Stein–Shakarchi · Shalit · Roe | 102 | Sí |
| [Teoría de categorías](matematicas/teoria_categorias/resumen_teoria_categorias.pdf) | Riehl · Leinster · Loregian | 82 | Sí |
| [Teoría analítica de números](matematicas/teoria_analitica_numeros/resumen_teoria_analitica_numeros.pdf) | Apostol · Kedlaya · Tao | 94 | Sí |
| [Topología algebraica](matematicas/topologia_algebraica/resumen_topologia_algebraica.pdf) | Hatcher · Shastri · Hatcher (*Vector Bundles and K-Theory*) | 127 | Sí |
| [Teoría de números](matematicas/teoria_numeros/resumen_teoria_numeros.pdf) | Apostol · Milne · Szamuely | 135 | Sí |
| [Geometría algebraica](matematicas/geometria_algebraica/resumen_geometria_algebraica.pdf) | Clader–Ross · *The Stacks Project* (cap. 26) · Conrad | 143 | Sí |

### Computación

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Algoritmos y estructuras de datos](computacion/algoritmos_estructuras_datos/resumen_algoritmos_estructuras_datos.pdf) | Erickson · Wirth | 73 | Sí |
| [C++ I: el lenguaje](computacion/cpp/cpp_lenguaje/resumen_cpp_lenguaje.pdf) | Eijkhout · Duffy · Stephens et al. · Stroustrup–Sutter | 49 | Sí |
| [C++ II: la biblioteca estándar](computacion/cpp/cpp_biblioteca/resumen_cpp_biblioteca.pdf) | Eijkhout · Duffy · Stephens et al. · Stroustrup–Sutter | 36 | Sí |
| [C++ III: programación genérica y diseño](computacion/cpp/cpp_diseno/resumen_cpp_diseno.pdf) | Stepanov–McJones · Alexandrescu · Gamma et al. · Joshi · Duffy | 30 | Sí |
| [C++ IV: rendimiento, numérica y paralelismo](computacion/cpp/cpp_rendimiento/resumen_cpp_rendimiento.pdf) | Eijkhout · Fog · Duffy | 29 | Sí |
| [Computación e información cuántica](computacion/computacion_cuantica/resumen_computacion_cuantica.pdf) | de Wolf · Preskill · Watrous | 130 | Sí |
| [Criptografía](computacion/criptografia/resumen_criptografia.pdf) | Boneh–Shoup · Goldwasser–Bellare · Barak | 164 | Sí |
| [Inteligencia artificial](computacion/inteligencia_artificial/resumen_inteligencia_artificial.pdf) | Prince · Zhang et al. · Aggarwal · Murphy | 249 | Sí |
| [Estructuras de la inteligencia artificial](computacion/estructuras_ia/resumen_estructuras_ia.pdf) | Prince · Bronstein et al. · Zhang et al. · Murphy · Roberts–Yaida · Sutton–Barto · Bertsekas · Jurafsky–Martin · Zong et al. · Chen–Takamura · Schulz–Bauckhage · Bach | 54 | Sí |
| [Redes de computadoras](computacion/redes/resumen_redes.pdf) | Peterson–Davie · Dordal | 155 | Sí |

### Economía y finanzas

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Microeconomía](economia/microeconomia/resumen_microeconomia.pdf) | Rubinstein · Ok · Varian · Pindyck–Rubinfeld · Miller · Nachbar · Echenique · Border · Stole · Osborne–Rubinstein | 148 | Sí |
| [Macroeconomía](economia/macroeconomia/resumen_macroeconomia.pdf) | Mankiw (*Macroeconomía* y *Principios*) · Ok · Cochrane · Hasanov et al. · Bertsekas · Liberzon · Sargent–Stachurski · Campante et al. · Açıkgöz · Werning (MIT OCW) | 217 | Sí |
| [Teoría de juegos y diseño de mecanismos](economia/teoria_juegos/resumen_teoria_juegos.pdf) | Karlin–Peres · Nisan et al. · Robinson–Goforth · Yildiz · Echenique | 213 | Sí |
| [Finanzas cuantitativas](finanzas/finanzas_cuantitativas/resumen_finanzas_cuantitativas.pdf) | Hull · Karatzas–Shreve · Di Nunno–Øksendal | 162 | Sí |

### Neurociencia

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Neurociencia general](neurociencia/neurociencia_general/resumen_neurociencia_general.pdf) | Henley · Hedges · Brain Facts | 133 | Sí |
| [Neurociencia computacional](neurociencia/neurociencia_computacional/resumen_neurociencia_computacional.pdf) | Izhikevich · Gerstner et al. · Deco–Kringelbach | 145 | Sí |

En Neurociencia general las demostraciones son justificaciones: el experimento, el mecanismo o el cálculo en que los
libros apoyan cada resultado.

### Física

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Relatividad general](fisica/relatividad_general/resumen_relatividad_general.pdf) | Reall · Carroll · Gourgoulhon · Choquet-Bruhat | 86 | Sí |
| [Mecánica clásica](fisica/mecanica_clasica/resumen_mecanica_clasica.pdf) | Seri · Tong · Wunsch · Usher · Chenciner · Pöschel | 74 | Sí |
| [Mecánica cuántica](matematicas/mecanica_cuantica/resumen_mecanica_cuantica.pdf) | Hall · Tong · Landsman | 172 | Sí |
| [Teoría cuántica de campos](fisica/teoria_cuantica_campos/resumen_teoria_cuantica_campos.pdf) | Tong · van Baal · Aitchison–Hey | 77 | Sí |
| [Cosmología](fisica/cosmologia/resumen_cosmologia.pdf) | Tong · Baumann · Wright · Fraknoi–Morrison–Wolff · Laine–Procacci | 147 | Parcial (deducciones) |
| [Electromagnetismo](fisica/electromagnetismo/resumen_electromagnetismo.pdf) | Tong · Likharev · Feynman–Leighton–Sands · Hehl–Obukhov–Rubilar · Wheeler–Feynman · Hartenstein–Hubert · Lazarovici | 81 | Sí |
| [Mecánica estadística y termodinámica](fisica/mecanica_estadistica/resumen_mecanica_estadistica.pdf) | Tong · Arovas · Wilde · Planck · Gibbs · Baxter · Duminil-Copin · Sethna · Jaynes · Goldstein et al. | 132 | Sí |

### Química

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Química: de los átomos a las reacciones](quimica/quimica_general/resumen_quimica_general.pdf) | Averill–Eldredge · Flowers et al. · McMurry · Soderberg I y II · Boyd | 84 | Parcial |

### Biología

| Materia | Libros | Págs. | Demostraciones |
|---|---|--:|:-:|
| [Microbiología y epidemiología](biologia/microbiologia_epidemiologia/resumen_microbiologia_epidemiologia.pdf) | Parker et al. · Török–Moran–Cooke · Vaughan–Victora–Chowdhury · Leyland–Groenewegen · Hernán–Robins · Chasnov · otros | 108 | Parcial (modelos) |

### Filosofía

| Materia | Obras | Págs. | Estado |
|---|---|--:|:-:|
| [Ética y filosofía política](filosofia/etica_filosofia_politica/resumen_etica_filosofia_politica.pdf) | Aristóteles, *Ética a Nicómaco* (salvo el libro IV) · Kant, *Fundamentación de la metafísica de las costumbres* · Mill, *El utilitarismo* · Moore, *Principia Ethica* (selección) · Cohen, Sen y Nussbaum, en *The Quality of Life* (selección) · Rawls, Nozick y MacIntyre (por artículos de enciclopedia) | 62 | Completo |
| [Filosofía de la mente y conciencia](filosofia/filosofia_mente/resumen_filosofia_mente.pdf) | Descartes y Hobbes · James · Lau · Block · Chalmers · Papineau · Frankish · Dennett · Goff · Salazar (ed.) | 50 | Completo |
| [Teoría del conocimiento](filosofia/teoria_conocimiento/resumen_teoria_conocimiento.pdf) | Descartes · Hume · Kant · Russell · Wittgenstein · Poincaré · Gettier (casi todos en parte) · Platón, Popper, Kuhn y Quine (a través de otros autores) | 74 | Completo |

#### Filósofos

Un tomo breve por autor, con su vida, su sistema, sus argumentos y las objeciones y respuestas.

| Filósofo | Obras y fuentes | Págs. |
|---|---|--:|
| [Confucio](filosofia/filosofos/confucio/resumen_confucio.pdf) | *Analectas* (completas) · Csikszentmihalyi · Fraser | 29 |
| [Laozi](filosofia/filosofos/laozi/resumen_laozi.pdf) | *Daodejing* (completo) · Chan | 27 |
| [Sócrates](filosofia/filosofos/socrates/resumen_socrates.pdf) | Platón, *Eutifrón*, *Apología* y *Critón* · selección de otros diálogos · Jenofonte · Aristófanes · Aristóteles · Nails | 27 |
| [Platón](filosofia/filosofos/platon/resumen_platon.pdf) | *República*, *Fedón*, *Menón*, *Banquete*, *Fedro*, *Parménides*, *Sofista*, *Político*, *Timeo* y *Filebo* (pasajes principales) · Aristóteles · Kraut · Silverman · Brown · Rickless | 33 |
| [Aristóteles](filosofia/filosofos/aristoteles/resumen_aristoteles.pdf) | *Metafísica*, *Física*, *Acerca del alma*, *Política*, *Poética* y tratados de lógica (pasajes principales) · Shields · Falcon · Smith · Cohen–Reeve · Miller | 37 |
| [Epicuro](filosofia/filosofos/epicuro/resumen_epicuro.pdf) | *Carta a Heródoto*, *Carta a Meneceo*, *Carta a Pítocles* (selección), *Máximas capitales* y *Sentencias vaticanas* · Lucrecio (selección) · Cicerón (selección) · Konstan · Luper | 27 |
| [Marco Aurelio](filosofia/filosofos/marco_aurelio/resumen_marco_aurelio.pdf) | *Meditaciones* (selección amplia) · Kamtekar · Durand–Shogry–Baltzly | 22 |
| [Agustín](filosofia/filosofos/agustin/resumen_agustin.pdf) | *El libre albedrío* · *Confesiones*, *La ciudad de Dios*, *La Trinidad*, *Enquiridión* y *La naturaleza del bien* (selección) · Tornau | 26 |
| [Avicena](filosofia/filosofos/avicena/resumen_avicena.pdf) | *Autobiografía*, *El trono*, *La predestinación* y *La salvación* (en parte) · *Compendio sobre el alma* (en parte) · al-Ghazali, *La incoherencia de los filósofos* (en parte) · Lizzini · Gutas · McGinnis · otros | 25 |
| [Tomás de Aquino](filosofia/filosofos/tomas_aquino/resumen_tomas_aquino.pdf) | *Suma de teología*, *Suma contra los gentiles* (libro I) y *La unidad del intelecto* (selección) · *El ente y la esencia* (un pasaje) · *Sobre la eternidad del mundo* · Pasnau · Finnis | 31 |
| [Maquiavelo](filosofia/filosofos/maquiavelo/resumen_maquiavelo.pdf) | *El príncipe* y *Discursos sobre la primera década de Tito Livio* (selección de capítulos) · Nederman | 32 |
| [Hobbes](filosofia/filosofos/hobbes/resumen_hobbes.pdf) | *Leviatán* (selección de capítulos) · objeciones a las *Meditaciones* de Descartes · Duncan · Lloyd–Sreedhar | 32 |
| [Descartes](filosofia/filosofos/descartes/resumen_descartes.pdf) | *Meditaciones metafísicas*, con las objeciones de Hobbes · *Discurso del método* · *Principios de la filosofía* (selección) · Hatfield · Newman · Shapiro · Kambouchner–Rouquayrol | 32 |
| [Spinoza](filosofia/filosofos/spinoza/resumen_spinoza.pdf) | *Ética* · *Tratado teológico-político* (selección de capítulos) · Nadler · Shein | 42 |
| [Locke](filosofia/filosofos/locke/resumen_locke.pdf) | *Ensayo sobre el entendimiento humano*, *Segundo tratado sobre el gobierno civil* y *Carta sobre la tolerancia* (selección) · Berkeley · Dewey · Hume · Uzgalis · Tuckness · otros | 38 |
| [Leibniz](filosofia/filosofos/leibniz/resumen_leibniz.pdf) | *Monadología* · *Discurso de metafísica* · *Teodicea* (selección) · Look · Feeney | 42 |
| [Hume](filosofia/filosofos/hume/resumen_hume.pdf) | *Tratado de la naturaleza humana*, las dos *Investigaciones*, *Diálogos sobre la religión natural* y *Ensayos* (selección) · Qu–Radcliffe · Cohon · Russell–Kraal · otros | 31 |
| [Rousseau](filosofia/filosofos/rousseau/resumen_rousseau.pdf) | *Discurso sobre las ciencias y las artes*, *Discurso sobre el origen de la desigualdad*, *Del contrato social* y *Emilio* (selección) · Wollstonecraft · Constant · Bertram | 32 |
| [Kant](filosofia/filosofos/kant/resumen_kant.pdf) | *Crítica de la razón pura*, *Crítica de la razón práctica*, *Crítica del juicio*, *Fundamentación de la metafísica de las costumbres* y *La paz perpetua* (selección) · Schopenhauer · Rohlf · Johnson–Cureton · otros | 33 |
| [Hegel](filosofia/filosofos/hegel/resumen_hegel.pdf) | *Fenomenología del espíritu*, *Enciclopedia* (Lógica y Espíritu) y *Filosofía del derecho* (en parte) · introducción a la *Filosofía de la historia* · Marx · Redding · Maybee | 24 |
| [Schopenhauer](filosofia/filosofos/schopenhauer/resumen_schopenhauer.pdf) | *El mundo como voluntad y representación* (vol. 1) · *El fundamento de la moral* · *La cuádruple raíz del principio de razón suficiente* · Wicks · Shapshay | 22 |
| [Mill](filosofia/filosofos/mill/resumen_mill.pdf) | *Sistema de lógica*, *Sobre la libertad*, *El utilitarismo*, *El sometimiento de las mujeres*, *El gobierno representativo* y *Autobiografía* (selección) · Macleod · Brink | 33 |
| [Kierkegaard](filosofia/filosofos/kierkegaard/resumen_kierkegaard.pdf) | *Temor y temblor*, *Ejercitación del cristianismo*, *El instante* y otros textos (selección de Hollander) · Lippitt–Evans | 20 |
| [Marx](filosofia/filosofos/marx/resumen_marx.pdf) | *Manuscritos de 1844* · *El capital* (libros I y III, selección) · *Manifiesto comunista* (con Engels) · otros textos · Croce · Wolff–Leopold | 23 |
| [Nietzsche](filosofia/filosofos/nietzsche/resumen_nietzsche.pdf) | *La genealogía de la moral* · *La gaya ciencia* · *Así habló Zaratustra* · *Más allá del bien y del mal* · *El crepúsculo de los ídolos* · otros textos · Anderson · Leiter · Wicks | 20 |
| [Russell](filosofia/filosofos/russell/resumen_russell.pdf) | *Los problemas de la filosofía* · «Sobre el denotar» · *Misticismo y lógica* · Irvine · Klement · Ludlow · Pigden · Deutsch–Marshall | 27 |
| [Wittgenstein](filosofia/filosofos/wittgenstein/resumen_wittgenstein.pdf) | *Tractatus* · *Investigaciones filosóficas* · *Sobre la certeza* · *Cuaderno azul* · Russell · Biletzki–Matar · Proops · Candlish–Wrisley · Miller–Sultanescu | 29 |
| [Heidegger](filosofia/filosofos/heidegger/resumen_heidegger.pdf) | *Los problemas fundamentales de la fenomenología* (introducción) · *Ser y tiempo* (a través de Wrathall) · Aho | 24 |
| [Sartre](filosofia/filosofos/sartre/resumen_sartre.pdf) | «El existencialismo es un humanismo» · *Cuestiones de método* · *Crítica de la razón dialéctica* (extractos) · *El ser y la nada* (a través de Reynolds–Renaudie) · Aho | 25 |
| [Beauvoir](filosofia/filosofos/beauvoir/resumen_beauvoir.pdf) | *Para una moral de la ambigüedad* · *El segundo sexo* (en parte) · Bergoffen–Burke · Aho | 29 |

En filosofía no hay demostraciones: cada tesis se presenta con sus argumentos, de las premisas a la conclusión, y con
las objeciones y respuestas que da la obra.

### Derecho

| Materia | Fuentes | Págs. | Estado |
|---|---|--:|:-:|
| [Teoría del derecho](derecho/teoria_derecho/resumen_teoria_derecho.pdf) | Tomás de Aquino · Austin · Holmes · Kelsen · Hart · Fuller · Dworkin · Raz · Kennedy · Alexy · Finnis | 58 | Completo |
| [Derecho constitucional y derechos humanos](derecho/derecho_constitucional/resumen_derecho_constitucional.pdf) | Constitución Política · Ley de la Jurisdicción Constitucional · Convención Americana · sentencias · Kelsen · Waldron · Hamilton · otros | 48 | Completo |
| [Derecho penal: teoría del delito](derecho/derecho_penal/resumen_derecho_penal.pdf) | Código Penal · Roxin · Jakobs · Zaffaroni · Beccaria · Arce Arias · Hurtado Pozo · otros | 49 | Completo |
| [Obligaciones y contratos](derecho/obligaciones_contratos/resumen_obligaciones_contratos.pdf) | Código Civil · Código de Comercio · Ley 7472 · Ataz López · Pérez Vargas · Markovits–Atiq · otros | 48 | Completo |
| [Derecho de seguros y financiero](derecho/derecho_seguros_financiero/resumen_derecho_seguros_financiero.pdf) | Leyes 8956, 8653, 7732, 7558, 7472, 9816 y 7786 · reglamentos SUGESE · Marano (ed.) · otros | 79 | Completo |

Los textos legales son de Costa Rica, en la versión vigente el 27 de diciembre de 2026. Es material de estudio, no
asesoría legal.

## Funcionamiento

1. **Redacción.** Cada resumen se escribe en LaTeX: un archivo principal `resumen_<materia>.tex` y un archivo por
   capítulo en `capitulos/`, todos con una plantilla común en formato de libro.
2. **Compilación.** Se compila con LuaLaTeX y Biber, y se verifica que no queden errores.
3. **Publicación.** Solo se publican los archivos de lectura: el PDF y la bibliografía. Los `.tex` y los archivos
   auxiliares de LaTeX permanecen en local.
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
| `matematicas/`, `computacion/`, `economia/`, `finanzas/`, `neurociencia/`, `fisica/`, `quimica/`, `biologia/`, `filosofia/` y `derecho/` (todos los resúmenes) | Hecho con IA (Claude) |

Cada carpeta de materia incluye un README que lo indica. No todos los commits de estos resúmenes registran
a Claude (Anthropic) como coautor; la referencia es esta tabla.
