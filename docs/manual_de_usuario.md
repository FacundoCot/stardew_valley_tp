# Manual de Usuario - Stardew Valley

## Índice

- [Instalación](#instalación)
- [Cómo ejecutar el juego](#cómo-ejecutar-el-juego)
- [Menú principal](#menú-principal)
- [Controles](#controles)
- [Un día en el juego](#un-día-en-el-juego)
- [La granja](#la-granja)
- [Las cuevas](#las-cuevas)
- [El pueblo](#el-pueblo)
- [Chat y regalos](#chat-y-regalos)
- [Jugar con amigos](#jugar-con-amigos)
- [Cheats](#cheats)
- [Configuración](#configuración)
- [Editor de mapas](#editor-de-mapas)
- [Problemas frecuentes](#problemas-frecuentes)

## Instalación

El juego funciona en Ubuntu 24.04. Desde la carpeta del proyecto:

```bash
chmod +x install.sh
./install.sh
```

El instalador descarga las dependencias, compila, ejecuta los tests y copia el juego en su carpeta de usuario. Durante el proceso puede pedir la contraseña de administrador.

Si al terminar no se reconocen los comandos, agregue la carpeta de binarios:

```bash
export PATH="$HOME/.local/bin:$PATH"
```

## Cómo ejecutar el juego

**1. Iniciar el servidor**, indicando un puerto:

```bash
stardew_server 8080
```

**2. Iniciar el cliente**, en otra terminal, indicando el servidor y el puerto:

```bash
stardew_client localhost 8080
```

Para jugar desde otra computadora, reemplace `localhost` por la dirección del servidor.

**Para cerrar**: el cliente se cierra con el botón de salida. El servidor, escribiendo `q` y Enter en su terminal.

## Menú principal

Al abrir el juego se pide un nombre de jugador. Ese nombre identifica sus partidas, así que conviene usar siempre el mismo.

| Opción | Qué hace |
|---|---|
| **Iniciar** | Crea una partida nueva |
| **Retomar** | Muestra sus partidas para continuarlas |
| **Unirse** | Entra a la partida de otra persona con un código |
| **Salir** | Cierra el juego |

Al iniciar una partida se elige la apariencia del personaje (cuerpo, pelo, ropa, sombrero y colores), el nombre de la granja y el mapa. Al unirse a otra partida solo se elige la apariencia.

## Controles

| Control | Acción |
|---|---|
| `W` `A` `S` `D` | Moverse |
| `1` a `9` | Seleccionar un objeto del inventario |
| Click izquierdo | Usar el objeto seleccionado o interactuar |
| `Enter` | Abrir el chat, y enviar el mensaje |
| `Esc` | Abrir o cerrar el menú, o cerrar un cofre u ofrenda |
| `F11` | Pantalla completa |

Para pasar de una zona a otra alcanza con caminar hasta la puerta, el camino o la escalera.

## Un día en el juego

El día va de las 6 am a las 2 am. Se empieza con pico, pala, regadera, espada y entre 0 y 100 monedas.

- **Energía**: las acciones la consumen. Con el 10 % o menos, se camina a la mitad de velocidad. Con 0, el personaje cae inconsciente.
- **Vida**: baja con los golpes y las trampas. Con el 20 % o menos, los ataques hacen la mitad de daño. Con 0, el personaje cae inconsciente.
- **Dormir**: haga click en la cama de la casa, estando cerca. Si termina el día en la cama, recupera toda la vida y la energía. Si no, solo la mitad.

El día termina a las 2 am o cuando todos los jugadores conectados están inconscientes. Entonces cada jugador debe confirmar el paso al día siguiente, y **la partida se guarda automáticamente**.

## La granja

### Cultivos

1. Seleccione la **pala** y haga click en una celda cultivable cercana.
2. Seleccione una **semilla** y haga click en la tierra preparada.
3. Riegue con la **regadera** cada vez que la planta lo pida.
4. Cuando esté lista, haga click sobre ella para cosecharla.

| Cultivo | Riegos por día | Días hasta la cosecha |
|---|---|---|
| Frutilla | 2 | 4 (después, cada 2) |
| Cebolla de verdeo | 3 | 2 |
| Papa | 2 (tolera saltear alguno) | 3 |
| Calabaza | 1 | 7 |

La calidad depende de regar y cosechar a tiempo, y de la suerte. A mejor calidad, mayor precio de venta.

### Animales

Compre animales a Marnie, selecciónelos en el inventario y haga click en la granja para ubicarlos. Haga click en el animal para recoger su producto.

| Animal | Producto | Frecuencia | Máximo por granja |
|---|---|---|---|
| Vaca | Leche | Cada 2 días | 5 |
| Gallina | Huevo | Todos los días | 10 |

### Cofres y decoración

Los cofres y los muebles se compran a Robin. Para ubicarlos, selecciónelos y haga click en la granja o en la casa.

Haga click en un cofre para abrirlo. Con un click sobre un objeto del inventario se guarda una unidad, y con un click sobre un objeto del cofre se retira una. Se cierra con `Esc`.

## Las cuevas

Hay 10 niveles. Siempre se entra por el primero, y cada nivel tiene una salida al exterior.

### Minería

Con el **pico** seleccionado, párese al lado de la piedra, mirando hacia ella, y haga click.

| Mineral | Particularidad |
|---|---|
| Carbón | Es el más rápido de conseguir |
| Lapislázuli | Puede romperse al picarlo |
| Plata | Puede atraer una manada de orcos |
| Oro | Aparece desde el nivel 5 |

### Enemigos

Para atacar, seleccione la **espada** y haga click cerca de un enemigo. Los enemigos persiguen al jugador cuando lo ven, así que las paredes sirven para esconderse.

| Enemigo | Consejo |
|---|---|
| Esqueleto | Revive al cabo de unos segundos |
| Orcos | Van en grupo. Evite que lo rodeen |
| Vampiros | Van en pareja. Si muere uno, el otro se vuelve más peligroso |
| Calavera | No se puede vencer. Las llamas verdes dañan más, pero son más lentas |

Tenga cuidado con los **pinches** y los **lanzallamas**, que se activan por tiempo. Los **cofres abandonados** contienen monedas.

## El pueblo

### Comerciantes

Acérquese a un comerciante y haga click sobre él. Después use estos comandos en el chat:

| Comando | Ejemplo |
|---|---|
| `/consultar_catalogo` | `/consultar_catalogo` |
| `/comprar producto cantidad` | `/comprar vacas 2` |
| `/vender producto cantidad` | `/vender orbe_oro 5` |

| Comerciante | Vende | Compra |
|---|---|---|
| Pierre | Semillas | Cultivos, leche y huevos |
| Clint | - | Minerales |
| Marnie | Animales | Animales |
| Robin | Cofres y decoración (cambia cada día) | - |

**Nombres de los productos**:

- **Semillas**: `semilla_frutilla`, `semilla_cebolla`, `semilla_papa`, `semilla_calabaza`
- **Cosecha**: `frutilla`, `cebolla`, `papa`, `calabaza`, `leche`, `huevo`
- **Minerales**: `orbe_carbon`, `orbe_lapislazuli`, `orbe_plata`, `orbe_oro`
- **Animales**: `vacas`, `gallinas`
- **Decoración**: `cofre`, `silla`, `sillon`, `barril_cerrado`, `barril_espadas`, `barril_agua`, `caja_1`, `caja_2`, `flores_1`, `flores_2`, `maceta`, `pozo`, `estatua`, `viga`

### Centro comunitario

**Completar todos los sets es el objetivo del juego.** Haga click en una ofrenda para ver qué pide. Para donar, seleccione el objeto y presione **Donar**. En el set de dinero, el botón ofrece todas sus monedas.

| Set | Requisito | Premio |
|---|---|---|
| Cultivos | 3 de cada cultivo, de calidad increíble o perfecta | 5 semillas de cada tipo |
| Metales | 10 carbón, 7 lapislázuli, 5 plata y 3 oro | 500 monedas |
| Animales | 5 leches y 10 huevos | Una vaca y dos gallinas |
| Pelea | 3 esqueletos en niveles consecutivos, una pareja de vampiros, 4 orcos del mismo grupo y salir de una sala con calavera sin recibir daño de enemigos | 25 % más de vida y energía |
| Dinero | 10.000 monedas | Al día siguiente, compras a mitad de precio y ventas al doble |

En multijugador, los sets se completan entre todos.

## Chat y regalos

- **Mensaje a todos**: presione `Enter`, escriba y vuelva a presionar `Enter`.
- **Mensaje privado**: comience con `@` y el nombre. Por ejemplo: `@dipa vamos a las mazmorras?`
- **Regalo**: seleccione un objeto, acérquese a otro jugador y haga click sobre él. La otra persona puede aceptarlo o rechazarlo. Se regala una unidad. Las herramientas y la cama no se pueden regalar.

## Jugar con amigos

1. Dentro de la partida, presione `Esc` y elija la opción para habilitar el multijugador.
2. Comparta el código que aparece.
3. Las demás personas eligen **Unirse** en el menú principal e ingresan ese código.

Pueden participar hasta 4 jugadores, un valor que se puede cambiar en la configuración.

## Cheats

Se escriben en el chat:

| Comando | Efecto |
|---|---|
| `/cheat vida 50` | Fija la vida, entre 0 y el máximo del personaje |
| `/cheat energia 50` | Fija la energía, entre 0 y el máximo del personaje |
| `/cheat oro 100` | Agrega monedas, o las quita si es negativo |
| `/cheat cultivos` | Riega todos los cultivos |
| `/cheat animales` | Deja listo el producto de todos los animales |
| `/cheat nivel` | Pasa al siguiente nivel de la cueva |
| `/cheat bundle tipo` | Completa un set: `cultivos`, `metales`, `animales`, `pelea` o `dinero` |
| `/cheat bundles` | Completa todos los sets |

## Configuración

Los archivos están en `~/.config/stardew_valley_tp`:

- **`game.toml`**: duración del día, precios, vida, energía, daño de la espada y cantidad de jugadores, entre otros.
- **`enemy.toml`**: vida, daño, velocidad y aparición de los enemigos.

Para aplicar los cambios hay que reiniciar el servidor. Volver a instalar el juego reemplaza estos archivos.

## Editor de mapas

Se abre con:

```bash
stardew_editor
```

### Crear un mapa

1. Elija una **zona**: granja, pueblo, una de las 10 cavernas, casa o centro comunitario.
2. Elija una **capa**:

| Capa | Uso |
|---|---|
| Pisos | Lo que se pisa |
| Paredes | Lo que bloquea el paso |
| Objetos | Objetos que bloquean el paso |
| Decoraciones | Adornos que no bloquean |
| Elementos | Puertas, comerciantes, enemigos, minerales, etc. |

3. Elija una **hoja de tiles**, el tamaño de la selección y el tile.
4. Con **Pintar** o **Borrar** seleccionado, haga click sobre el mapa. Puede arrastrar el mouse.
5. Para ubicar elementos, elija la capa de elementos y el tipo.

### Menú

| Opción | Qué hace |
|---|---|
| **Archivo > Nuevo** | Comienza un mapa vacío |
| **Archivo > Abrir** | Edita un mapa existente |
| **Archivo > Guardar** | Guarda el mapa |
| **Mapa > Validar** | Muestra los problemas del mapa |

### Para poder jugar el mapa

- Guárdelo en `~/.local/share/stardew_valley_tp/maps`, con un nombre sin espacios ni puntos.
- Valídelo antes de jugar.
- Revise que se pueda caminar entre todas las puertas y escaleras de cada zona.
- Deje la cama y las ofrendas sobre suelo libre.
- No cambie el nombre del archivo por fuera del editor.

## Problemas frecuentes

| Problema | Solución |
|---|---|
| "No se pudo crear la partida" | El motivo aparece en la terminal del servidor. Suele ser un mapa inválido |
| El mapa no aparece en la lista | Verifique que esté en la carpeta de mapas |
| Los cambios del mapa no se ven | Reinicie el servidor |
| El servidor no inicia | Verifique que el puerto esté libre y que exista la configuración |
| No se puede unir a una partida | Verifique el código y que la partida tenga habilitado el multijugador |
