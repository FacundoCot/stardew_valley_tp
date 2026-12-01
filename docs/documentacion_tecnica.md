# Documentación Técnica - Stardew Valley

Este documento describe la arquitectura y la estructura técnica del proyecto.

## Índice

- [Arquitectura general](#arquitectura-general)
- [Arquitectura del servidor](#arquitectura-del-servidor)
- [Componentes principales del servidor](#componentes-principales-del-servidor)
- [Flujos principales](#flujos-principales)
- [Colas de comunicación](#colas-de-comunicación)
- [Protocolo](#protocolo)
- [Formato de los mapas](#formato-de-los-mapas)
- [Arquitectura del cliente](#arquitectura-del-cliente)
- [Editor de mapas](#editor-de-mapas)
- [Configuración](#configuración)
- [Persistencia](#persistencia)
- [Manejo de errores](#manejo-de-errores)
- [Tests](#tests)

## Arquitectura general

El proyecto consta de tres programas:

- **Servidor** (`stardew_server`): controla el universo del juego. Tiene toda la lógica, el paso del tiempo y la persistencia.
- **Cliente** (`stardew_client`): envía las acciones del usuario y muestra lo que el servidor le informa. No toma decisiones de juego.
- **Editor** (`stardew_editor`): crea los mapas. No necesita al cliente ni al servidor para ejecutarse.

```mermaid
flowchart LR
    E[Editor] -->|guarda| M[(Mapas .toml)]
    M -->|lee| S[Servidor]
    C1[Cliente 1] <-->|protocolo propio sobre TCP| S
    C2[Cliente 2] <-->|protocolo propio sobre TCP| S
    CFG[(game.toml y enemy.toml)] -->|lee| S
    S <-->|guarda y carga| P[(Partidas .json)]
```

| Carpeta | Contenido |
|---|---|
| `server_src/` | Servidor |
| `client_src/` | Cliente: menú en Qt (`menu/`) y juego en SDL (`game/`) |
| `common_src/` | Código compartido: sockets, colas, hilos, mundo y mensajes |
| `editor/` | Editor y mapas (`editor/maps/`) |
| `config/` | Archivos de configuración |
| `tests/` | Tests del protocolo |

## Arquitectura del servidor

### Clases principales

```mermaid
classDiagram
    class Server
    class Acceptor
    class ClientHandler
    class ClientReceiver
    class ClientSender
    class ClientRegistry
    class MenuGamesMonitor
    class GameRuntime
    class GameLoop
    class GameManager
    class GameActionHandler {
        <<interface>>
    }
    class ClientAction {
        <<abstract>>
        +execute(handler)
    }
    class Game
    class WorldCatalog
    class WorldLoader
    class SaveDisc

    Server *-- Acceptor
    Server *-- ClientRegistry
    Server *-- MenuGamesMonitor
    Acceptor *-- ClientHandler
    ClientHandler *-- ClientReceiver
    ClientHandler *-- ClientSender
    ClientHandler --> MenuGamesMonitor
    MenuGamesMonitor *-- GameRuntime
    MenuGamesMonitor *-- SaveDisc
    MenuGamesMonitor --> WorldCatalog
    WorldCatalog ..> WorldLoader
    GameRuntime *-- GameManager
    GameRuntime *-- GameLoop
    GameRuntime o-- Game
    GameLoop --> GameManager
    GameManager --> Game
    GameManager --> ClientRegistry
    GameManager ..|> GameActionHandler
    ClientAction ..> GameActionHandler
```

### Modelo del juego

```mermaid
classDiagram
    class Game
    class World
    class Zone {
        <<abstract>>
    }
    class Enemy {
        <<abstract>>
        +act(world, dt)
        +take_damage(damage)
    }
    class EnemyWorld {
        <<interface>>
        +can_walk()
        +visible_player()
        +enemy_at()
        +damage_player()
        +spawn_projectile()
    }
    class Merchant
    class Animal {
        <<abstract>>
    }

    Game o-- World
    World o-- Zone
    Zone <|-- FarmZone
    Zone <|-- VillageZone
    Zone <|-- CaveLevel
    Zone <|-- InteriorZone
    Game *-- Player
    Player *-- Storage
    Game *-- Enemy
    Enemy <|-- Skeleton
    Enemy <|-- Orc
    Enemy <|-- Vampire
    Enemy <|-- Skull
    Enemy ..> EnemyWorld
    Game *-- EnemySpawner
    Game *-- Projectile
    Game *-- Trap
    Game *-- GameClock
    Game *-- CommunityCenter
    CommunityCenter *-- FightSetTracker
    Game *-- FarmPlot
    FarmPlot o-- Crop
    Game *-- Chest
    Game *-- Animal
    Animal <|-- Cow
    Animal <|-- Chicken
    Game *-- Merchant
    Merchant <|-- Pierre
    Merchant <|-- Clint
    Merchant <|-- Robin
    Merchant <|-- Marnie
```

### Hilos

```mermaid
flowchart TB
    MAIN["Hilo principal (Server): espera la q por terminal"] --> ACC["Hilo Acceptor"]
    ACC --> CH1["Hilo ClientHandler (1 por cliente)"]
    CH1 -->|al entrar a una partida| CR["Hilo ClientReceiver"]
    CH1 -->|al entrar a una partida| CS["Hilo ClientSender"]
    CR -->|ClientAction| AQ[["Cola de acciones (1 por partida)"]]
    AQ --> GL["Hilo GameLoop (1 por partida)"]
    GL -->|ServerMessage, vía ClientRegistry| OQ[["Cola de salida (1 por cliente)"]]
    OQ --> CS
    SK(("Socket")) --> CR
    CS --> SK
```

Los recursos compartidos entre hilos están protegidos:

- **`Game`**: un mutex propio. Los métodos públicos lo toman y los terminados en `_unlocked` suponen que ya está tomado.
- **`MenuGamesMonitor`**, **`WorldCatalog`** y **`ClientRegistry`**: monitores con su propio mutex.
- **`Queue`**: cola bloqueante y cerrable.

El `World` es inmutable luego de cargarse (`shared_ptr<const World>`), por lo que varias partidas pueden compartir el mismo mapa.

## Componentes principales del servidor

### Server (hilo principal)

**Responsabilidad**: crear los componentes y controlar el ciclo de vida del servidor.

- Crea el registro de clientes, el monitor de partidas y el `Acceptor`.
- Espera la letra `q` por la entrada estándar para terminar ordenadamente.

### Acceptor

**Responsabilidad**: aceptar conexiones.

- Crea un `ClientHandler` por cliente.
- Elimina a los clientes desconectados (*reap*) al aceptar uno nuevo.
- Al terminar, detiene a todos los clientes.

### ClientHandler

**Responsabilidad**: atender a un cliente.

- Durante el menú, recibe pedidos y los deriva a `MenuGamesMonitor`.
- Al entrar a una partida, envía el mundo y lanza `ClientReceiver` y `ClientSender`.

### ClientReceiver y ClientSender

- **`ClientReceiver`**: convierte cada mensaje en un `ClientAction` y lo encola en la partida.
- **`ClientSender`**: toma los mensajes de la cola de salida y los envía por el socket.

Cada acción es una clase derivada de `ClientAction` (patrón *Command*), que se ejecuta sobre la interfaz `GameActionHandler`.

### MenuGamesMonitor

**Responsabilidad**: administrar las partidas.

- Crea partidas, permite unirse por código y lista las partidas y los mapas.
- Carga las partidas guardadas recién cuando alguien entra.
- Controla que a una partida no multijugador solo entre su dueño.

### GameLoop y GameManager

- **`GameLoop`**: un hilo por partida, a 60 iteraciones por segundo. Procesa las acciones pendientes y avanza el mundo, recuperando las iteraciones atrasadas.
- **`GameManager`**: implementa `GameActionHandler`. Traduce las acciones en llamadas a `Game`, interpreta los comandos del chat y envía el estado a cada jugador.

### Game

**Responsabilidad**: lógica de una partida.

Mantiene los jugadores, los enemigos, los cultivos, los animales, los cofres, los comerciantes, el reloj y el centro comunitario. Cada jugador recibe el estado de la zona en la que está.

### Enemigos

Los enemigos no conocen a `Game`: actúan a través de la interfaz `EnemyWorld`.

| Enemigo | Aparición | Comportamiento |
|---|---|---|
| Esqueleto | Solo | Cuerpo a cuerpo. Revive al tiempo en el mismo lugar |
| Orco | A lo sumo un grupo de 3 a 6 por ingreso, con cierta probabilidad | Cuerpo a cuerpo. Puede dejar plata |
| Vampiros | En pareja | Cuerpo a cuerpo. Si muere uno, el otro entra en frenesí. Pueden revivir si hay un jugador inconsciente o malherido cerca |
| Calavera | A lo sumo una por cueva | Lanza llamas azules o verdes. No recibe daño |

- **Visión**: detectan al jugador dentro de su radio y sin paredes en el medio. Los de cuerpo a cuerpo van hasta el último lugar donde lo vieron y lo olvidan a los 2 segundos.
- **Colisión**: no entran a una celda ocupada por otro enemigo o por un jugador.
- **Ataque**: golpean por distancia real desde celdas vecinas, con una espera antes del primer golpe.

### WorldCatalog, WorldLoader y World

- **`WorldCatalog`**: lista los mapas y guarda en memoria los ya cargados.
- **`WorldLoader`**: lee el TOML, lo valida y construye las zonas y los portales.
- **`World`**: verifica la coherencia del conjunto, por ejemplo que todos los portales sean alcanzables.

## Flujos principales

### Crear una partida y cargar el mapa

```mermaid
sequenceDiagram
    actor U as Usuario
    participant C as Cliente
    participant H as ClientHandler
    participant M as MenuGamesMonitor
    participant W as WorldCatalog
    participant L as WorldLoader
    participant G as Game

    U->>C: Elige mapa, nombre y apariencia
    C->>H: CREATE_GAME
    H->>M: create_game(...)
    M->>W: get(nombre del mapa)
    alt El mapa ya está en memoria
        W-->>M: World
    else El mapa no está en memoria
        W->>L: load(nombre, directorio)
        L->>L: Lee el TOML
        L->>L: Valida capas, zonas y elementos
        L->>L: Arma grillas, portales y llegadas
        L->>L: Construye el World, que valida la accesibilidad
        L-->>W: World
        W-->>M: World
    end
    alt El mapa no es válido
        M-->>H: Resultado con error
        H->>H: Registra el motivo en la consola
        H-->>C: ERROR
    else El mapa es válido
        M->>G: Crea Game con World y configuración
        M->>G: add_player_auto(...)
        M->>M: Crea GameRuntime e inicia GameLoop
        M-->>H: Código de partida
        H-->>C: GAME_CREATED
        H-->>C: WORLD_INFO
        H->>H: Inicia ClientReceiver y ClientSender
    end
```

### Entrar a una cueva

```mermaid
sequenceDiagram
    participant R as ClientReceiver
    participant L as GameLoop
    participant G as Game
    participant W as World
    participant S as EnemySpawner
    participant CC as CommunityCenter

    R->>L: MoveAction (por la cola)
    L->>G: move_player(...)
    G->>W: portal_at(celda)
    W-->>G: Portal hacia una cueva
    opt El jugador viene de otra cueva
        G->>CC: on_player_left_room
    end
    G->>G: Mueve al jugador al punto de llegada
    alt No hay otro jugador en la cueva
        G->>G: Borra los enemigos y proyectiles anteriores
        G->>S: populate(cueva, celdas bloqueadas)
        S->>S: Sortea parejas de vampiros, esqueletos y calavera
        S->>S: Sortea si hay un grupo de orcos
        S->>S: Asigna puntos y descarta celdas ocupadas
        S-->>G: Enemigos nuevos
    else Hay otro jugador en la cueva
        G->>G: Mantiene los enemigos actuales
    end
    G->>CC: on_player_entered_room(hay calavera)
    L->>G: game_state(jugador)
    Note over L,G: El estado enviado incluye los enemigos de la cueva
```

Los puntos posibles de aparición son los que define el mapa. Como se reparten al azar en cada ingreso, la misma cueva puede tener enemigos distintos.

### Atacar a un enemigo

```mermaid
sequenceDiagram
    actor U as Usuario
    participant C as Cliente
    participant M as GameManager
    participant G as Game
    participant E as Enemy
    participant CC as CommunityCenter

    U->>C: Click con la espada seleccionada
    C->>M: INTERACT (celda)
    M->>G: interact(jugador, celda)
    G->>G: Verifica espada, cueva y cooldown
    G->>G: Busca un enemigo atacable a 2 celdas o menos
    opt Hay un enemigo al alcance
        G->>E: take_damage(daño)
        opt El enemigo muere
            G->>G: Entrega lo que suelta el enemigo
            G->>CC: on_enemy_killed
            opt Es un vampiro
                G->>E: on_partner_died (a la pareja)
            end
        end
    end
    G->>G: Quita los enemigos muertos y descuenta energía
    G-->>M: Resultado
    M-->>C: GAME_STATE
```

Si el jugador tiene el 20 % de su vida o menos, su golpe hace la mitad del daño.

## Colas de comunicación

| Cola | Tipo | Descripción |
|---|---|---|
| Acciones de la partida | `Queue<std::shared_ptr<ClientAction>>` | De los `ClientReceiver` al `GameLoop` |
| Salida del cliente | `Queue<ServerMessage>` | Del `GameLoop` a cada `ClientSender` |
| Respuestas (cliente) | `Queue<ServerMessage>` | Del `Receiver` al menú y al juego |
| Comandos (cliente) | `Queue<ClientMessage>` | Del menú o del juego al `Sender` |

## Protocolo

Es un protocolo binario propio sobre sockets TCP bloqueantes. Cada mensaje comienza con un byte que identifica su tipo. Los números de más de un byte viajan en *big endian*, los textos van precedidos por su longitud y las coordenadas se envían como enteros, multiplicadas por 100.

La comunicación tiene dos etapas:

1. **Menú**: pedido y respuesta. El cliente informa su nombre de usuario, lista partidas y mapas, y crea una partida o se une a una.
2. **Partida**: el servidor envía una vez el mundo completo (`WORLD_INFO`) y luego, en forma continua, el estado (`GAME_STATE`). El cliente envía acciones de manera independiente.

La serialización del mundo está en `common_src/world_serialization`, compartida por ambos extremos, y lleva un número de versión.

## Formato de los mapas

Los mapas son archivos TOML que genera el editor. El nombre del archivo debe coincidir con su campo `name`.

```toml
name = "map_1"
tile_size = 16
width = 180
height = 120

[[layer]]
name = "walls"
solid = true

[[zone]]
kind = "cave"
level = 1
width = 180
height = 120

[[zone.tile]]
x = 96
y = 22
sheet = "Caverns/Environment/Dungeon_Tileset.png"
col = 8
row = 1
layer = "ground"

[[zone.element]]
type = "enemy"
x = 96
y = 25

[[sheet]]
path = "Caverns/Environment/Dungeon_Tileset.png"
tile_w = 16
tile_h = 16
```

**Zonas**: `farm`, `village`, `house`, `community_center` y `cave` con niveles del 1 al 10.

**Capas**:

| Capa | Sólida |
|---|---|
| `ground` | No |
| `walls` | Sí |
| `objects` | Sí |
| `decor` | No |

Una celda es caminable si tiene algún tile y ninguno es sólido. Las celdas vacías se consideran pared. Las celdas con un portal siempre son caminables.

**Elementos**: marcan portales, comerciantes, cama, zonas cultivables, ofrendas, puntos de aparición, minerales, trampas y cofres abandonados.

**Validaciones del servidor**:

- Están todas las zonas y los elementos obligatorios, sin repetirse.
- Los elementos de piso están sobre celdas caminables.
- El oro no aparece antes del nivel 5.
- Cada cueva tiene al menos un punto de aparición de enemigos.
- Cada portal tiene una celda vecina libre para la llegada.
- Desde cada punto de llegada se puede caminar hasta todos los portales de la zona.

## Arquitectura del cliente

```mermaid
classDiagram
    class Menu
    class MainWindow
    class Client
    class Receiver
    class Sender
    class ClientProtocol
    class EventHandler
    class Visual
    class Loader
    class Camera

    Menu ..> MainWindow
    Menu *-- Sender
    Client *-- Sender
    Receiver --> ClientProtocol
    Sender --> ClientProtocol
    Client *-- EventHandler
    Client *-- Visual
    Client *-- Loader
    Client *-- Camera
    Client ..> MapVisual
    Client *-- PlayerVisual
    Client *-- EnemyView
    Client *-- Inventory
    Client *-- ChestView
    Client *-- ChatView
    Client *-- GiftReceiver
    Client *-- MenuInGame
    Client *-- GameEnder
    Client *-- AudioManager
    MapVisual *-- CommunityCenterView
```

El cliente pasa por dos etapas sobre la misma conexión: primero el menú en Qt (`Menu`) y después el juego en SDL (`Client`).

Usa tres hilos durante la partida:

- **Principal**: lee los eventos, actualiza las vistas y dibuja.
- **`Receiver`**: recibe los mensajes del servidor. Se comparte entre el menú y el juego.
- **`Sender`**: envía las acciones.

En cada cuadro, el cliente convierte los eventos de SDL en acciones mediante `EventHandler`, toma los mensajes recibidos, actualiza las vistas con el último estado y dibuja.

## Editor de mapas

| Clase | Responsabilidad |
|---|---|
| `MainWindow` | Ventana, herramientas y menú |
| `MapScene` | Dibujo y edición de una zona |
| `SheetScene` | Selección de tiles |
| `MapFile` | Lectura y escritura del TOML |
| `MapValidator` | Validación del mapa según `map_rules.h` |

## Configuración

| Archivo | Contenido |
|---|---|
| `game.toml` | Jugador, duración del día, precios, cultivos, energía, trampas, minería y animales |
| `enemy.toml` | Vida, daño, velocidad, visión, ataque, lo que sueltan y aparición de cada enemigo |

Los dos se leen al iniciar el servidor. Si falta un valor o es inválido, el servidor informa cuál es y no arranca.

| Ruta instalada | Contenido |
|---|---|
| `~/.local/bin` | Binarios |
| `~/.local/share/stardew_valley_tp/data` | Imágenes, fuentes y sonidos |
| `~/.local/share/stardew_valley_tp/maps` | Mapas |
| `~/.local/share/stardew_valley_tp/saves` | Partidas guardadas |
| `~/.config/stardew_valley_tp` | Configuración |

## Persistencia

`SaveDisc` guarda cada partida en un archivo JSON con el nombre de su código, y lo reescribe por completo en cada guardado. Se guarda cuando todos los jugadores conectados confirman el paso al día siguiente.

Se persisten los jugadores con su inventario, los cultivos, la decoración, los cofres, los animales, el centro comunitario, el mapa utilizado y si la partida es multijugador.

## Manejo de errores

| Error | Cuándo ocurre | Qué se hace |
|---|---|---|
| `ClosedQueue` | Se cierra una cola | Termina el hilo que la usaba |
| `LibError` y `ResolverError` | Fallan los sockets o la resolución de nombres | Se cierra la conexión o el programa informa el error |
| Mapa inválido | Al crear o cargar una partida | Se rechaza el pedido y se registra el motivo en la consola |
| Configuración inválida | Al iniciar el servidor | Se informa el campo y el servidor no arranca |
| Error al guardar | Al pasar de día | Se avisa a los jugadores por el chat |

Si se desconecta un cliente, la partida y el servidor continúan. Al cerrar el servidor se cierran los sockets de todos los clientes.

## Tests

Los tests del protocolo usan GoogleTest y están en `tests/protocol_test.cpp`. Se ejecutan con:

```bash
./build/taller_tests
```
