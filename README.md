# Stardew Valley

Trabajo práctico final de **Taller de Programación - Cátedra Veiga (FIUBA)**, segundo cuatrimestre de 2026.

Versión reducida de Stardew Valley, desarrollada en C++20 con SDL2 y Qt, bajo una arquitectura cliente-servidor con un protocolo de comunicación propio. Permite jugar individualmente o en modo multijugador cooperativo, cultivar, criar animales, comerciar, explorar mazmorras y completar el centro comunitario. Incluye un editor de mapas independiente. [Gameplay](https://discord.com/channels/758354783223939092/1558971763705122876/1577470800699727903).

## Integrantes

- Matias Vazquez Morales
- Facundo Manuel Cot
- Ignacio Berango
- Andres Cucchiarini

## Instalación

El proyecto está pensado para Ubuntu 24.04. Desde la raíz del repositorio, ejecutar:

```bash
chmod +x install.sh
./install.sh
```

El instalador descarga las dependencias, compila el proyecto, ejecuta los tests e instala los binarios, assets y archivos de configuración.

Si las dependencias ya están instaladas, también se puede compilar y ejecutar los tests manualmente:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/taller_tests
cmake --install build --prefix "$HOME/.local"
```

## Ejecución

Iniciar el servidor:

```bash
~/.local/bin/stardew_server 8080
```

En otra terminal, iniciar el cliente:

```bash
~/.local/bin/stardew_client localhost 8080
```

Para conectarse desde otra computadora, reemplazar `localhost` por la dirección IP del servidor. Para cerrar el servidor, ingresar `q` y presionar Enter.

El editor de mapas se ejecuta de forma independiente:

```bash
~/.local/bin/stardew_editor
```

## Documentación

- [Manual de usuario](docs/manual_de_usuario.md)
- [Documentación técnica](docs/documentacion_tecnica.md)
- [Manual de proyecto](docs/manual_de_proyecto.md)

## Créditos y copyright

Las implementaciones originales de `Socket`, `Resolver`, `ResolverError`, `LibError`, `Queue` y `Thread`, utilizadas y adaptadas en `common_src/`, pertenecen a **Martín Di Paola**, docente de la cátedra.

Copyright © Martín Di Paola — código base provisto por la cátedra.

Stardew Valley es un juego original de ConcernedApe. Este proyecto es una adaptación con fines académicos y no está afiliado al juego original. Los assets pertenecen a sus respectivos autores.
