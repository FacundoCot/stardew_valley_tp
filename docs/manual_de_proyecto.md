# Manual de Proyecto - Stardew Valley

Taller de Programación - Cátedra Veiga - 2do cuatrimestre de 2026

## Índice

- [División de tareas](#división-de-tareas)
- [Cronograma](#cronograma)
- [Entorno de desarrollo](#entorno-de-desarrollo)
- [Uso de inteligencia artificial](#uso-de-inteligencia-artificial)
- [Semanas de trabajo](#semanas-de-trabajo)
- [Evolución del mapa](#evolución-del-mapa)
- [Dificultades encontradas](#dificultades-encontradas)

## División de tareas

La división de tareas la decidimos entre los integrantes del grupo.

- **Matias Vazquez Morales**: mundo y zonas, carga de mapas en el servidor, enemigos y combate, trampas y minería.
- **Facundo Manuel Cot**: sockets e hilos del servidor, inventario, cofres, chat, guardado de partidas, comercio, cultivos, animales, centro comunitario, regalos, cheats y tests de protocolo.
- **Ignacio Berango**: menú en Qt, editor de mapas, protocolo del cliente, sonidos del menú y del juego, e instalador.
- **Andres Cucchiarini**: cliente en SDL, renderizado, cámara e hilos del cliente.

## Cronograma

El proyecto se desarrolló en 7 semanas, del 13 de octubre al 1 de diciembre de 2026. Cada semana se cuenta de martes a martes.

| Semana | Período | Foco principal |
|---|---|---|
| 1 | 13/10 - 20/10 | Comunicación cliente-servidor |
| 2 | 20/10 - 27/10 | Hilos, menú y partidas separadas |
| 3 | 27/10 - 3/11 | Game loop y primer menú en Qt |
| 4 | 3/11 - 10/11 | Inventario, enemigos iniciales y personalización |
| 5 | 10/11 - 17/11 | Zonas, chat, guardado y cambio de día |
| 6 | 17/11 - 24/11 | Comercio, cultivos, enemigos y base del editor |
| 7 | 24/11 - 1/12 | Mapa general, integración de funcionalidades e instalador |

## Entorno de desarrollo

### Herramientas

Se usó Visual Studio Code como entorno de desarrollo. Según el integrante, se trabajó sobre Linux, Docker o WSL. El control de versiones se hizo con Git y GitHub, con una rama por funcionalidad que se integraba a `dev`.

### Librerías externas

- **SDL2, SDL2_image, SDL2_mixer, SDL2_ttf y SDL2pp**: gráficos, imágenes, audio y texto del cliente.
- **Qt**: menú previo a la partida y editor de mapas.
- **toml++**: lectura de los archivos de configuración y de los mapas.
- **nlohmann/json**: guardado de partidas.
- **GoogleTest**: tests del protocolo.

La compilación se hace con CMake, en C++20.

## Uso de inteligencia artificial

Se usaron herramientas de inteligencia artificial para:

- verificar el código y buscar errores;
- entender el código escrito por los otros integrantes;
- modularizar funciones;
- verificar la lógica y el funcionamiento de lo implementado.

## Semanas de trabajo

### Semana 1 (13/10 - 20/10)

**Matias Vazquez Morales**:

Primera versión de `Game`, `GameManager` y `ClientRegistry`, con un mapa inicial y movimiento validado por el servidor. Documentación interna de esos archivos.

**Facundo Manuel Cot**:

Creación del repositorio. Implementación inicial del protocolo y de los hilos del servidor.

**Ignacio Berango**:

**Andres Cucchiarini**:

Estructura de compilación con CMake y Makefile, y configuración de los hooks. Primera versión del protocolo del cliente.

---

### Semana 2 (20/10 - 27/10)

**Matias Vazquez Morales**:

**Facundo Manuel Cot**:

Separación entre menú y partidas: un monitor para el menú, y los hilos de envío y recepción durante la partida. Avance en los hilos del servidor.

**Ignacio Berango**:

Ajustes de CMake para poder compilar el proyecto con Qt.

**Andres Cucchiarini**:

Hilos de recepción y envío del cliente, comunicados por colas. Lectura del teclado para mover al personaje.

---

### Semana 3 (27/10 - 3/11)

**Matias Vazquez Morales**:

**Facundo Manuel Cot**:

Servidor funcionando con el movimiento de los jugadores.

**Ignacio Berango**:

Recepción de mensajes en el protocolo del cliente. Menú base en Qt con sus imágenes.

**Andres Cucchiarini**:

`Chronometer`, que calcula cuánto esperar y cuántas iteraciones simular en el game loop.

---

### Semana 4 (3/11 - 10/11)

**Matias Vazquez Morales**:

Vida de los jugadores. Primera versión de los enemigos y de la lógica de ataque.

**Facundo Manuel Cot**:

Incorporación del cronómetro al servidor. Clases de ítem, stack y almacenamiento, inventario y base de los cofres. Reloj del juego.

**Ignacio Berango**:

Página de personalización del personaje, página para ingresar el código multijugador y plantilla para retomar partidas. Ajustes en los protocolos.

**Andres Cucchiarini**:

Modo ventana y pantalla completa, con la cámara ajustada al tamaño de la ventana.

---

### Semana 5 (10/11 - 17/11)

**Matias Vazquez Morales**:

Reemplazo del mapa inicial por un mundo dividido en zonas, con portales y un catálogo de mundos. Envío del mundo al cliente.

**Facundo Manuel Cot**:

Chat, cambio de día, guardado de partidas y listado para retomarlas. Energía y fin forzado del día. Opción multijugador. Separación entre lo que ve el jugador en su zona y la posición general de los jugadores.

**Ignacio Berango**:

Vista previa del personaje, clase `Menu` que separa Qt de SDL y `AppearanceTranslator`, que traduce la apariencia a recortes de las imágenes.

**Andres Cucchiarini**:

Renderizado del reloj y del inventario con sus objetos y monedas, selección de objetos con el teclado y cierre ordenado del menú.

---

### Semana 6 (17/11 - 24/11)

**Matias Vazquez Morales**:

Nuevos tipos de celda (pasto, camino y árbol). Implementación de los cuatro enemigos, los proyectiles, la aparición por cueva y la configuración de enemigos en TOML.

**Facundo Manuel Cot**:

Catálogo de objetos, configuración en TOML, comerciantes, compra y venta. Cultivos. Listado de partidas filtrado por nombre.

**Ignacio Berango**:

Página inicial de nombre de usuario. Base del editor: escena de dibujo, borrado, selector de tiles y primer guardado de mapas.

**Andres Cucchiarini**:

Barras de vida y energía, y renderizado del personaje con animación.

---

### Semana 7 (24/11 - 1/12)

**Matias Vazquez Morales**:

Carga de los mapas creados en el editor, con su validación, y nuevo formato de envío al cliente. Trampas, zona arable y minería. Colisión, visión y aparición de los enemigos. Corrección del mapa `water` y limpieza de código del servidor.

**Facundo Manuel Cot**:

Decoración, cofres, animales, centro comunitario, regalos y cofres abandonados. Acción única de interacción. Cheats. Tests de protocolo. Ataque del jugador.

**Ignacio Berango**:

Editor: abrir y crear mapas, interiores, elementos especiales, validaciones y arrastre. Mapas `map_1` y `water`. Selector de mapa y retomar partida en el menú. Música y sonidos. Instalador.

**Andres Cucchiarini**:

Renderizado del mapa, de los comerciantes, de los cultivos, de los enemigos y de los minerales. Chat, audio y orientación del personaje. Vistas de los cofres, del centro comunitario y de los regalos. Botón de salida y pantalla de fin del juego.

## Evolución del mapa

El mapa fue la parte del proyecto que más cambió desde los primeros commits hasta la versión final.

| Etapa | Fecha | Cómo era |
|---|---|---|
| 1. Grilla única | 19/10 | Una clase `Map` con una sola grilla de texto: `#` pared, `.` piso y `S` punto de aparición |
| 2. Mundo por zonas | 13/11 | Granja, pueblo y 10 cuevas construidos por código y unidos por portales |
| 3. Más tipos de celda | 18/11 | Se agregan pasto, camino y árbol |
| 4. Primer mapa del editor | 25/11 | `map_1.toml`: granja, pueblo, 10 cuevas, casa y centro comunitario, en capas |
| 5. Carga desde archivo | 26/11 | El servidor deja de construir el mundo por código y lo lee del TOML |
| 6. Varios mapas | 29/11 - 30/11 | Se agrega `water` y se puede elegir el mapa al crear la partida |
| 7. Versión final | 1/12 | Se corrigen los mapas y se elimina el mundo construido por código |

En los primeros días trabajamos con mapas distintos: el servidor usaba una habitación rectangular vacía, generada por código, que alcanzaba para probar el movimiento. No tenía zonas, capas ni imágenes.

El cambio más grande fue el de la semana 5, cuando esa grilla se reemplazó por un `World` compuesto por zonas. A partir de ahí cada zona pudo tener sus propias reglas. El segundo cambio importante fue el de la semana 7, cuando se hizo un mapa general en el editor y ese archivo pasó a ser la fuente de verdad para el servidor y el cliente.

Un ejemplo de lo que cambió en el camino son las camas: al principio la granja tenía cuatro posiciones de cama definidas por código, y en la versión final hay una sola cama dentro de la casa, ubicada desde el editor.

## Dificultades encontradas

- **Mapas distintos al comienzo**: empezar con mapas propios de cada parte permitió avanzar en paralelo, pero obligó a rehacer la carga, el envío y el dibujo del mapa cuando se pasó al mapa general.
- **Coherencia entre el editor y el servidor**: el servidor exige reglas que el editor no valida, como que todos los portales sean alcanzables. El mapa `water` no se podía jugar porque un puente del pueblo estaba pintado en una capa sólida.
- **Desfase entre protocolos**: los dos extremos se modificaban en paralelo, y varias veces hubo que emparejar el orden y los campos de los mensajes.
- **Integración de ramas**: buena parte de la lógica del juego está en un mismo archivo del servidor, por lo que las ramas tendían a generar conflictos.
