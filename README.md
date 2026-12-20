# Stardew Valley multijugador · TP Final de Taller de Programación (FIUBA)

Versión reducida y multijugador de Stardew Valley escrita en C++. Un servidor corre varias partidas a la vez, y cada jugador se conecta desde un cliente gráfico para cultivar, explorar la mina, comerciar y chatear con los demás. Incluye un editor de mapas.

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![SDL2](https://img.shields.io/badge/SDL2-gráficos%20y%20sonido-1D4ED8)
![Qt](https://img.shields.io/badge/Qt-lobby%20y%20editor-41CD52?logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-build-064F8C?logo=cmake&logoColor=white)
![Linux](https://img.shields.io/badge/Ubuntu%20%2F%20Debian-soportado-E95420?logo=ubuntu&logoColor=white)

[![Trailer del juego](https://img.youtube.com/vi/nlSJ9aIDiTs/maxresdefault.jpg)](https://www.youtube.com/watch?v=nlSJ9aIDiTs)

*Hacé click en la imagen para ver el trailer.*

## Índice

1. [Integrantes](#integrantes)
2. [Características](#características)
3. [Tecnologías](#tecnologías)
4. [Instalación](#instalación)
5. [Uso](#uso)
6. [Tests](#tests)
7. [Documentación técnica](#documentación-técnica)
8. [Manual de juego](#manual-de-juego)
9. [Créditos y licencias](#créditos-y-licencias)

## Integrantes

| Nombre | Padrón |
| --- | --- |
| [Mateo Addesi](https://github.com/mateoaddesi) | 112443 |
| [Santiago Jakim](https://github.com/jakimm7) | 112351 |
| [Lorenzo Puchetta](https://github.com/Lpuchetta) | 112706 |
| [Luisina Tagliani](https://github.com/luitagliani) | 112230 |

## Características

- **Multijugador en red:** un servidor puede correr varias partidas al mismo tiempo, cada una con varios jugadores.
- **Lobby:** crear una partida eligiendo mapa y personaje, cargar una partida guardada o unirse con un código de invitación.
- **Granja:** preparar la tierra, sembrar, regar y cosechar cultivos de distinta calidad.
- **Mina:** minerales para picar, trampas y enemigos para combatir con la espada.
- **Comercio e inventario:** compra y venta con comerciantes, cofres para guardar objetos y regalos entre jugadores.
- **Chat:** mensajes para toda la partida o privados a un jugador.
- **Guardado de partidas:** el servidor guarda el progreso para retomarlo más tarde.
- **Editor de mapas:** permite crear y editar mundos propios y exportarlos a `.toml`.

## Tecnologías

| Componente | Tecnología |
| --- | --- |
| Lenguaje | C++20 |
| Cliente de juego | SDL2 (gráficos, sonido y texto) con libSDL2pp |
| Lobby y editor de mapas | Qt (Widgets) |
| Red | Sockets TCP con protocolo binario propio |
| Concurrencia | Hilos, colas bloqueantes y monitores |
| Configuración y mapas | TOML (toml++) |
| Compilación | CMake |
| Tests | GoogleTest |

## Instalación

Requiere Ubuntu o Debian. Desde la raíz del repo:

```bash
cd stardew
./install.sh
./install.sh --sin-dependencias  # si las dependencias ya están instaladas
```

Queda instalado en:

| Qué | Dónde |
| --- | --- |
| Ejecutables | `~/.local/bin` |
| Librerías de SDL | `~/.local/lib/stardew_valley` |
| Assets, mapas y partidas | `~/.local/share/stardew_valley` |
| Configuración del servidor | `~/.config/stardew_valley/server.toml` |

Si `~/.local/bin` no está en el `PATH`, agregar a `~/.bashrc`:

```bash
export PATH="$HOME/.local/bin:$PATH"
```

> [!NOTE]
> Para actualizar, volver a correr `./install.sh --sin-dependencias`. Reinstalar no borra los mapas viejos de `~/.local/share/stardew_valley/maps`, pero sí reemplaza `~/.config/stardew_valley/server.toml` por la del repo.

## Uso

```bash
taller_server <puerto>   # servidor
taller_cliente           # cliente: host y puerto se ingresan en el lobby
taller_editor            # editor de mapas
```

Los mapas incompletos no se cargan, y el servidor lista lo que les falta.

## Tests

Los tests usan GoogleTest y prueban el protocolo sobre sockets reales y la lógica del juego. El script de instalación compila sin tests; para correrlos, desde `stardew/`:

```bash
cmake -S . -B build
cmake --build build -j"$(nproc)"
./build/taller_tests
```

## Documentación técnica

Cada documento está escrito por los integrantes que desarrollaron esa parte del proyecto:

| Documento | Qué explica |
| --- | --- |
| [Protocolo e hilos](docs/protocolo_e_hilos.md) | Arquitectura cliente-servidor, hilos, sincronización y formato de cada mensaje |
| [Servidor](docs/servidor.md) | Organización del servidor y del modelo del juego |
| [Cliente SDL](docs/sdl.md) | Cliente gráfico, comunicación con el servidor y renderizado |
| [Lobby y editor](docs/lobby_y_editor.md) | Interfaces en Qt del lobby y del editor de mapas |

## Manual de juego

### Conectarse a una partida

1. Iniciá el servidor con `taller_server <puerto>` (si todavía no está iniciado) y el cliente con `taller_cliente`.
2. En el lobby, ingresá tu nombre, la IP y el puerto del servidor y elegí **Conectar**.
3. En el menú principal podés crear una partida (nombre, mapa y personaje), cargar una sala disponible o unirte con un código de invitación. Al confirmar, se abre la partida.

### Controles básicos

| Acción | Tecla |
| --- | --- |
| Moverse | `W` `A` `S` `D` o las flechas |
| Elegir objeto o herramienta | `1` a `9` |
| Usar el objeto seleccionado | `Espacio` |
| Recoger el objeto más cercano | `E` |
| Abrir el chat y enviar | `Enter` |
| Pausa y menú | `Esc` |
| Mostrar u ocultar el mapa de la zona | `M` |

- El resultado de `Espacio` depende del objeto: la espada ataca, y las herramientas y semillas hacen su acción, como preparar la tierra, sembrar o regar.
- Para mandar un mensaje privado, escribí en el chat `@<nombre del jugador> <mensaje>`.
- Algunas acciones se hacen con el mouse: hablar con comerciantes, elegir qué comprar o vender, entrar a zonas o dar regalos a otros jugadores.

### Editor de mapas

Ejecutá `taller_editor` para abrirlo. Elegí **Nuevo mundo** para empezar o **Abrir (.toml)** para editar un mapa existente.

- Desde el panel lateral podés cambiar de zona, elegir elementos de la paleta, editar las capas de suelo y objetos, colocar entidades y definir el punto de aparición.
- El botón derecho borra en el lienzo. También se puede ajustar el tamaño de la zona y ver las colisiones.
- **Guardar (.toml)** exporta el mapa. Los mapas incompletos no se pueden cargar en una partida, y el servidor informa qué datos faltan.

## Créditos y licencias

- Las clases `Thread`, `Queue` y `Socket` (en `common_src/`) pertenecen a la cátedra y fueron tomadas de los repositorios [hands-on-threads](https://github.com/eldipa/hands-on-threads) y [hands-on-sockets-in-cpp](https://github.com/eldipa/hands-on-sockets-in-cpp). Ese código se distribuye bajo la licencia GNU General Public License v2.0 (GPLv2).
- Proyecto desarrollado para la materia Taller de Programación de la Facultad de Ingeniería de la Universidad de Buenos Aires (FIUBA).
