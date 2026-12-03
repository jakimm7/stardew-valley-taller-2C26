# Documentación técnica: protocolo e hilos

Este documento describe cómo se comunican el cliente y el servidor, qué hilos tiene cada programa y cómo se sincronizan. Las rutas son relativas a `stardew/`.

## Índice

1. [Arquitectura general](#1-arquitectura-general)
2. [Hilos](#2-hilos)
3. [Sincronización](#3-sincronización)
4. [Ciclos de vida](#4-ciclos-de-vida)
5. [Protocolo: formato](#5-protocolo-formato)
6. [Protocolo: organización del código](#6-protocolo-organización-del-código)
7. [Mensajes del cliente al servidor](#7-mensajes-del-cliente-al-servidor)
8. [Mensajes del servidor al cliente](#8-mensajes-del-servidor-al-cliente)
9. [Tipos compuestos](#9-tipos-compuestos)
10. [Tests](#10-tests)
11. [Decisiones de diseño](#11-decisiones-de-diseño)

---

## 1. Arquitectura general

El servidor guarda el estado del mundo, aplica las reglas, avanza el tiempo y persiste las partidas. El cliente solo envía lo que quiere realizar el usuario y dibuja lo que el servidor le retorna, vía SDL.

- Comunicación por **TCP con sockets bloqueantes**, usando el `Socket` provisto por la cátedra.
- **Protocolo binario propio**, salvo el mapa, que viaja como TOML dentro de un string.
- Un servidor puede tener **varias partidas a la vez**, cada una con su propio hilo de juego. A cada partida se le pueden unir varios jugadores; el máximo es `max_players` en `config/server.toml`.

```
┌──────────── Cliente ────────────┐            ┌──────────────────── Servidor ─────────────────────┐
│ Lobby (Qt) ─┐                   │            │                                                   │
│             ├─ ClientProtocol ──┼── TCP ─────┼─ ClientHandler ─ ReceiverHandler ─┬─ LobbyHandler │
│ Juego (SDL) ┘                   │            │   (uno por conexión)              └─ GameSession  │
└─────────────────────────────────┘            │                                    (una por       │
                                               │                                     partida)      │
                                               └───────────────────────────────────────────────────┘
```

---

## 2. Hilos

### 2.1 Servidor

| Hilo | Clase | Cantidad | Qué hace |
|---|---|---|---|
| Main | `Server` (`server_src/server.cpp`) | 1 | Arranca el `Acceptor` y espera `q` por la entrada estándar para cerrar el servidor. |
| Acceptor| `Acceptor` (`server_src/network/acceptor.cpp`) | 1 | Acepta conexiones y crea un `ClientHandler` por cliente. Antes de cada `accept` libera los handlers de clientes que ya se fueron. |
| Receiver | `ServerReceiver` (`server_receiver.cpp`) | 1 por cliente (jugador) | Lee mensajes del socket y se los pasa a su `ReceiverHandler`. |
| Sender | `ServerSender` (`server_sender.cpp`) | 1 por cliente (jugador) | Saca respuestas de la cola `outgoing` del cliente y las manda. |
| Game Loop | `GameLoop` (`server_src/game/game_loop.cpp`) | 1 por partida activa | Procesa los comandos de los jugadores, avanza el mundo a `ticks_per_second` (30) y manda las novedades. |

**Por ejemplo**, con 2 jugadores en una partida, el servidor tiene **7 hilos**: main, acceptor, 2 × (receiver + sender) y un `GameLoop`.

```
main ──► Acceptor ──► por cliente: ClientHandler
                        ├─ ServerReceiver ──► ReceiverHandler ──┬─► LobbyHandler ──► GamesManager
                        │                                       └─► GameSession.incoming
                        └─ ServerSender ◄── outgoing (Queue<ServerResponseDTO>, máx. 1000)

por partida: GameLoop ── try_pop(incoming) ──► GameWorld ──► ClientsManager.try_push(outgoing de cada jugador)
```

Todos heredan de `Thread` (`common_src/thread.h`). Solo el `GameLoop` de una partida modifica su `GameWorld`: los demás hilos le hacen pedidos a través de la cola `incoming`.

### 2.2 Cliente

| Hilo | Clase | Qué hace |
|---|---|---|
| Main | `Client` (`client_src/client.cpp`) | Corre el lobby (Qt) y después el juego (SDL). En el juego, en cada frame (60 por segundo) lee el teclado, procesa las respuestas recibidas y dibuja. |
| Sender | `ClientSender` (`client_src/network/client_sender.cpp`) | Saca operaciones de la cola `outgoing` y las manda. |
| Receiver | `ClientReceiver` (`client_src/network/client_receiver.cpp`) | Recibe respuestas y las pone en la cola `incoming`. |

**En el lobby no hay hilos extra:** `lobby_backend` manda un pedido y espera la respuesta desde el hilo de Qt. Son pedidos cortos (listar, crear, unirse, cargar), y en ese momento el servidor no manda mensajes por su cuenta. Los hilos sender y receiver existen solo mientras dura la partida (`Game::execute`).

---

## 3. Sincronización

### 3.1 Colas

`Queue<T>` (`common_src/queue.h`) es una cola bloqueante con `push`, `pop`, `try_push`, `try_pop` y `close`. Cerrarla despierta a quien esté esperando con una excepción `ClosedQueue`. Es el mecanismo para terminar los hilos de forma ordenada.

| Cola | Tipo | Tope | Quién escribe | Quién lee |
|---|---|---|---|---|
| `ClientHandler::outgoing` | `ServerResponseDTO` | 1000 | Receiver (ClientHandler), lobby, `GameLoop` | Sender (ClientHandler) |
| `GameSession::incoming` | `PlayerOperation` (`{player_id, OperationDTO}`) | sin tope | Receiver (ClientHandler) | `GameLoop` |
| `Game::outgoing` (Cliente) | `OperationDTO` | sin tope | Hilo main (Cliente) | Sender (Cliente) |
| `Game::incoming` (Cliente) | `ServerResponseDTO` | sin tope | Receiver (Cliente) | Hilo main (Cliente) |

**El `GameLoop` nunca se bloquea:** saca comandos con `try_pop` y manda respuestas con `try_push`. Si la cola de un jugador está llena porque no lee sus mensajes, `ClientsManager` la cierra y ese jugador queda desconectado. Así un cliente lento no frena la partida de los demás.

Del lado del cliente pasa lo mismo: el hilo main consume `incoming` con `try_pop`, así que dibujar nunca espera a la red.

### 3.2 Monitores

| Monitor | Archivo | Qué protege |
|---|---|---|
| `GamesManager` | `server_src/game_session/games_manager.cpp` | Las partidas activas (`games`), las guardadas en disco (`stored_games`), las que se están cerrando (`closing`) y la lista de mapas. |
| `GameSession` | `server_src/game_session/game_session.cpp` | Los miembros de una partida, quién está conectado y si es multijugador. |
| `ClientsManager` | `server_src/game_session/clients_manager.cpp` | Las colas de salida de los jugadores de una partida (`send_to`, `broadcast`, `broadcast_except`). |

Cada método público toma el `mutex` una sola vez y hace toda la operación adentro, de modo que no hay *check-then-act* entre hilos. Por ejemplo, crear o buscar una partida y meter al jugador pasa con el mismo lock tomado (`create_and_enter`, `join_and_enter`, `load_and_enter`). Así otra conexión no puede cerrar la partida en el medio.

El orden de los locks es siempre `GamesManager` → `GameSession` → `ClientsManager`. Nunca se toman en el orden inverso.

### 3.3 Estado sin monitor

- **`GameWorld`, `GameSaver` y todo el modelo del juego:** los usa solo el `GameLoop` de su partida.
- **`ReceiverHandler` y `LobbyHandler`:** los usa solo el receiver de su conexión.
- **`Protocol` (el socket) y su buffer de envío:** el receiver solo lee y el sender solo escribe, y cada uno usa su propio (de)serializador. El buffer de envío lo usa únicamente el sender.

---

## 4. Ciclos de vida

### 4.1 Conexión y lobby

1. El `Acceptor` recibe la conexión, crea un `ClientHandler` y arranca su receiver y sender.
2. Mientras el cliente está en el lobby, `ReceiverHandler` le pasa cada mensaje de `SESSION_ADMIN` al `LobbyHandler` e ignora los de otros dominios.
3. Al crear, unirse o cargar una partida, `GamesManager` busca o crea la `GameSession` y la sesión registra al jugador. La sesión:
   - manda la confirmación (con el mapa en TOML) a la cola del jugador;
   - agrega esa cola al `ClientsManager` de la partida;
   - encola un `SESSION_ADMIN` interno para que el `GameLoop` agregue al jugador al mundo.
4. El `GameLoop` procesa ese mensaje en `handle_join`: agrega al jugador al mundo, guarda la partida y avisa a los demás jugadores conectados que se unió (ver 4.8). Al jugador nuevo le manda la hora y el estado de su zona.
5. A partir de ahí, `ReceiverHandler` manda todos los mensajes a la cola `incoming` de la partida, salvo `SETTINGS/MULTIPLAYER` y `SETTINGS/EXIT_GAME`, que resuelve la conexión.

Una partida guardada inactiva **se activa recién cuando se sabe que el jugador puede entrar**: por ejemplo, si el código es de una partida multijugador y el nombre no está usado. Así un intento rechazado no deja una partida corriendo sin jugadores.

### 4.2 Volver al lobby (misma conexión)

1. El cliente manda `SETTINGS/EXIT_GAME`, cierra su cola de salida y espera a su receiver.
2. El servidor saca al jugador de la partida (`GameSession::remove_player`) y responde `SETTINGS/EXIT_GAME`.
3. El receiver del cliente termina al recibir esa respuesta. La conexión vuelve al lobby y la usa `lobby_backend`.

### 4.3 Salir del juego

1. El cliente manda `SESSION_ADMIN/EXIT_CLIENT` y hace `shutdown` del socket.
2. En el servidor, `ReceiverHandler::handle` devuelve `false`, el receiver sale del loop, saca al jugador de la partida y cierra `outgoing`.
3. El sender recibe `ClosedQueue`, hace `shutdown` del socket y termina.

Si el cliente se cae sin avisar, el receiver recibe `ConnectionClosed` y sigue el mismo camino.

En los tres casos (volver al lobby, salir del juego o caerse), `GameSession::remove_player` encola un `SETTINGS/EXIT_GAME` interno. El `GameLoop` lo procesa en `handle_leave`: saca al jugador del mundo, guarda y avisa a los demás jugadores que se desconectó (ver 4.8).

### 4.4 Cliente que no lee sus mensajes

1. `ClientsManager::try_send` no puede encolar (la cola tiene 1000 mensajes) y cierra la cola del jugador.
2. El sender recibe `ClosedQueue` y hace `shutdown` del socket.
3. El receiver, que estaba bloqueado en `recv`, recibe `ConnectionClosed` y saca al jugador de la partida.

### 4.5 Fin de una partida

Cuando sale el último jugador, `GamesManager::release_if_empty`:
1. con el lock tomado, mueve la sesión de `games` a `closing`;
2. sin el lock, la destruye. El destructor de `GameSession` frena el `GameLoop`, cierra `incoming` y hace `join`. El loop termina y hace el guardado final;
3. con el lock tomado de nuevo, la pasa a `stored_games`.

Mientras la partida está en `closing`, su código no se le puede dar a otra partida nueva.

### 4.6 Cierre del servidor (`q`)

1. `Acceptor::stop` hace `shutdown` y `close` del socket de escucha. El `accept` bloqueado falla y el acceptor sale del loop.
2. `Acceptor::kill_all` llama a `ClientHandler::kill` para cada cliente: cierra su cola, hace `shutdown` del socket y `join` de sus dos hilos.
3. `GamesManager::stop_all` destruye las partidas, y cada una hace su guardado final.

Los clientes conectados reciben `ConnectionClosed`, la cola `incoming` del cliente se cierra y el juego termina solo. En cambio, si se cierra un cliente, el servidor y el resto de los jugadores siguen.

### 4.7 Cómo se destraba cada espera bloqueante

| Hilo bloqueado en | Se destraba con |
|---|---|
| `accept` | `shutdown` + `close` del socket de escucha |
| `recv` (receiver) | `shutdown` del socket |
| `Queue::pop` (sender) | `close` de la cola |
| `sleep_for` (`GameLoop`) | Termina solo, en menos de un tick. Antes se pide `stop` y se cierra `incoming` |

### 4.8 Avisos de conexión y desconexión

Cuando un jugador entra o sale de una partida, el resto de los jugadores conectados ve un aviso en el chat, por ejemplo `Partida: Juan se unio a la partida` o `Partida: Juan se desconecto de la partida`.

- **Mensaje:** se reutiliza `SERVER_IMPULSE/CHAT_UPDATE` en modo `PUBLIC_CHAT`, con remitente `"Partida"`. No hace falta un mensaje nuevo en el protocolo y el cliente lo muestra igual que cualquier otro mensaje de chat.
- **Quién lo arma:** `GameWorld::build_presence_notice(player_id, joined)`. Pone el id del jugador que entra o sale en `actor_id`, para que ningún otro cliente lo tome como un mensaje propio.
- **Quién lo manda:** el `GameLoop`, con `ClientsManager::broadcast_except(player_id, ...)`, a todos los jugadores de la partida menos el que entra o sale.
  - **Al entrar** (`handle_join`), se manda después de agregarlo al mundo.
  - **Al salir** (`handle_leave`), el aviso se arma **antes** de `GameWorld::remove_player`, porque después el jugador ya no está en el mundo y no se puede obtener su nombre. Se manda después de sacarlo.
- **Los tres casos de salida avisan igual:** volver al lobby, salir del juego y caerse la conexión pasan todos por `GameSession::remove_player`, que encola el `EXIT_GAME` interno que procesa `handle_leave`.
- **Envío sin bloqueo:** `broadcast_except` usa `try_send`, así que un jugador que no lee sus mensajes no frena el aviso a los demás (ver 4.4).

---

## 5. Protocolo: formato

### 5.1 Estructura de un mensaje

Todo mensaje, en las dos direcciones, empieza con dos bytes:

```
[dominio: uint8_t][acción: uint8_t][campos según dominio y acción...]
```

No hay un largo total al principio. Lo que sigue a dominio y acción tiene un formato fijo, definido por esa combinación, y quien recibe sabe exactamente qué leer. Algunos campos dependen de otro campo anterior del mismo mensaje, por ejemplo la `sub_action`.

### 5.2 Tipos primitivos

| Tipo | Tamaño | Detalle |
|---|---|---|
| `uint8_t` | 1 byte | Sin signo |
| `uint16_t` | 2 bytes | Sin signo, big endian (`htons`/`ntohs`) |
| `uint32_t` | 4 bytes | Sin signo, big endian (`htonl`/`ntohl`) |
| `string` | `uint16_t` + bytes | Largo y contenido, hasta 65535 bytes |
| `long_string` | `uint32_t` + bytes | Largo y contenido, hasta 16 MB (`MAX_LONG_STRING`). Solo el mapa |
| `bool` | `uint8_t` | 0 o 1 |
| lista | `uint16_t` + elementos | Cantidad y elementos, hasta 65535 |

Los límites se controlan **en los dos lados**. Si se supera alguno al enviar, se lanza `ProtocolError` antes de mandar nada. Si se supera al recibir, también se lanza `ProtocolError`.

### 5.3 Dominios

| Valor | Dominio | Dirección | Para qué |
|---|---|---|---|
| 0 | `SESSION_ADMIN` | C→S y S→C | Lobby: crear, unirse, cargar, listar y salir |
| 1 | `MOVEMENT` | C→S y S→C | Moverse |
| 2 | `MAP` | C→S y S→C | Mapa general (C→S) y estado completo de una zona (S→C) |
| 3 | `INTERACT` | C→S y S→C | Usar ítems, cofres, cama, comerciantes, regalos, muebles, centro comunitario |
| 4 | `CHAT` | C→S y S→C | Chat entre jugadores y con comerciantes |
| 5 | `SETTINGS` | C→S y S→C | Multijugador, pausa y volver al lobby |
| 6 | `SERVER_IMPULSE` | S→C | Novedades que el servidor manda por su cuenta |
| 7 | `CHEAT` | C→S | Cheats (la respuesta reutiliza `STATS_UPDATE`) |

### 5.4 Envío atómico

Cada mensaje se arma entero en un buffer (`Protocol::send_*`) y se manda con una sola llamada a `sendall` (`Protocol::flush`). Si algo falla mientras se arma, por ejemplo un string demasiado largo, `discard_pending` vacía el buffer y no se manda nada. Así nunca queda un mensaje a medias en el socket y el otro extremo no se desincroniza.

### 5.5 Errores

| Excepción | Cuándo | Qué hace quien la recibe |
|---|---|---|
| `ConnectionClosed` | El otro extremo cerró: `recvall` o `sendall` devolvió menos bytes | Salida normal del hilo, sin loguear |
| `ProtocolError` | Dominio o acción desconocidos, sub-acción inválida o límite superado | El receiver del servidor desconecta al cliente y lo loguea. Los senders descartan ese mensaje y siguen |
| `LibError` | Error de sistema del socket | Se trata como desconexión |

---

## 6. Protocolo: organización del código

```
common_src/protocol.{h,cpp}        Protocol: primitivas send_*/receive_*, buffer, flush
common_src/dto_codec.{h,cpp}       DtoCodec: tipos compuestos (cada send junto a su receive)
common_src/dtos.h                  OperationDTO (C→S), ServerResponseDTO (S→C) y DTOs compuestos
common_src/protocol_constants.h    Dominios, acciones, sub-acciones, tipos y estados
common_src/protocol_error.h        ProtocolError
common_src/connection_closed.h     ConnectionClosed

server_src/network/server_protocol.{h,cpp}      Elige el (de)serializador por dominio
server_src/network/server_deserializer.{h,cpp}  *_SD: uno por dominio (C→S)
server_src/network/server_serializer.{h,cpp}    *_SS: uno por dominio (S→C)

client_src/network/client_protocol.{h,cpp}                   Elige el (de)serializador por dominio
client_src/network/client_serializer.{h,cpp}                 *_CS: uno por dominio (C→S)
client_src/network/client_deserializer.{h,cpp}               *_CD: uno por dominio (S→C)
```

- **Dos niveles de despacho:** `ServerProtocol` y `ClientProtocol` tienen un mapa `dominio → (de)serializador`. Cada (de)serializador tiene un mapa `acción → función` (`actionDispatcher`), que se arma en su constructor. Cuando el formato depende de una sub-acción, hay un tercer mapa (`SubDispatcher`).
- **Agregar un mensaje** es agregar una entrada en el serializador de un lado y en el deserializador del otro, más su test.
- **El formato de los tipos compuestos está escrito una sola vez,** en `DtoCodec`, y lo usan los cuatro lados.
- **Los (de)serializadores no son dueños del socket:** reciben una referencia al `Protocol`, que pertenece a `ServerProtocol` o `ClientProtocol`.

---

## 7. Mensajes del cliente al servidor

Formato de cada acción, después de `[dominio][acción]`.

### `SESSION_ADMIN` (0)

| Acción | Valor | Campos |
|---|---|---|
| `CREATE_GAME` | 0 | `string` nombre de la partida, `string` nombre del jugador, `uint8_t` id del mapa, `skin` |
| `JOIN_GAME` | 1 | `string` código, `string` nombre del jugador, `skin` |
| `LOAD_GAME` | 2 | `uint16_t` id de la partida |
| `EXIT_CLIENT` | 3 | sin campos |
| `LIST_MAPS` | 4 | sin campos |
| `LIST_GAMES` | 5 | `string` nombre del jugador |

### `MOVEMENT` (1)

`UP` 0, `DOWN` 1, `RIGHT` 2, `LEFT` 3 y `STOP` 4, sin campos. El jugador sigue moviéndose en esa dirección hasta recibir `STOP`.

### `MAP` (2)

`OPEN_WORLD_MAP` 0 y `CLOSE_WORLD_MAP` 1, sin campos. Mientras el mapa está abierto, el servidor le manda `PLAYERS_LOCATION` periódicamente.

### `INTERACT` (3)

| Acción | Valor | Campos |
|---|---|---|
| `PLAYER` (regalos) | 0 | `uint8_t` sub-acción (`GIFT_OFFER`/`GIFT_ACCEPT`/`GIFT_REJECT`), `uint16_t` otro jugador, `uint16_t` slot (solo se usa en la oferta) |
| `CHEST` | 1 | `uint8_t` sub-acción (`CHEST_OPEN`/`STORE`/`TAKE`), `uint16_t` slot de origen, `uint16_t` id del cofre, `uint8_t` cantidad (0 = todo el slot) |
| `MERCHANT` | 2 | `uint16_t` id del comerciante |
| `INVENTORY` | 3 | `uint8_t` sub-acción, `uint16_t` slot. Si la sub-acción es `FURNITURE`, también `uint16_t` x, `uint16_t` y |
| `BED` | 4 | sin campos |
| `LOOT` | 5 | `uint16_t` id del ítem en el piso |
| `COMMUNITY_CENTER` | 6 | `uint8_t` sub-acción (`CC_STATUS`/`DONATE_ITEM`/`DONATE_GOLD`/`CLAIM`/`START_COMBAT`), `uint16_t` slot |
| `DECORATION` | 7 | `uint8_t` sub-acción (`DECORATION_PICK_UP`/`DECORATION_MOVE`/`BED_MOVE`), `uint16_t` id del mueble, `uint16_t` x, `uint16_t` y |
| `WARP` | 8 | `uint16_t` id de la salida. Click en una salida (granja, pueblo, mina, edificios), igual que el click a un NPC. El servidor valida que exista en la zona del jugador y que esté a 2 baldosas o menos |

### `CHAT` (4)

| Acción | Valor | Campos |
|---|---|---|
| `MERCHANT_CHAT` | 0 | `uint16_t` id del comerciante, `string` comando (`consultar_catalogo`, `comprar vacas 2`, ...) |
| `PLAYER_CHAT` | 1 | `uint8_t` modo (`PRIVATE_CHAT` 0 / `PUBLIC_CHAT` 1), `string` mensaje. Si es privado, también `string` destinatario |

### `SETTINGS` (5)

`MULTIPLAYER` 0, `EXIT_GAME` 1, `PAUSE_GAME` 2 y `RESUME_GAME` 3, sin campos. La pausa solo tiene efecto si el jugador está solo en la partida.

### `CHEAT` (7)

| Acción | Valor | Campos |
|---|---|---|
| `SET_HP`, `SET_ENERGY`, `ADD_GOLD`, `REMOVE_GOLD` | 0 a 3 | `uint16_t` cantidad |
| `COMPLETE_BUNDLE` | 4 | `uint8_t` número de set (1 a 5) |
| `COMPLETE_ALL_BUNDLES`, `COMPLETE_DUNGEON_LVL`, `CARE_ALL_CROPS`, `CARE_ALL_ANIMALS` | 5 a 8 | sin campos |

---

## 8. Mensajes del servidor al cliente

### `SESSION_ADMIN` (0)

| Acción | Campos |
|---|---|
| `CREATE_GAME`, `JOIN_GAME`, `LOAD_GAME` | `uint8_t` estado, `uint16_t` id del jugador, `string` mensaje de error, `skin`, `long_string` mapa en TOML |
| `LIST_MAPS` | lista de `MapInfo` |
| `LIST_GAMES` | lista de `GameInfo` |

El cliente recibe el mapa completo al entrar, así que no necesita tener el archivo del mapa.

### `MOVEMENT` (1)

`UP`/`DOWN`/`RIGHT`/`LEFT`: `uint8_t` estado, `uint16_t` x, `uint16_t` y, `uint16_t` energía. Es la respuesta al que se movió. Los demás jugadores de la zona reciben un `ENTITY_UPDATE`.

### `MAP` (2): estado completo de una zona

La acción es el índice de la zona (0 a 254). Campos: `uint16_t` vida, `uint16_t` energía, `uint16_t` oro, lista de `Entity` (con skin) y lista de `InventorySlot`. Se manda al entrar a la partida, al cambiar de zona, al empezar el día y cuando cambia algo que afecta a toda la zona.

### `INTERACT` (3)

| Acción | Campos |
|---|---|
| `PLAYER` | `uint8_t` estado, `uint8_t` sub-acción, `uint16_t` otro jugador, lista de `InventorySlot`, `string` mensaje |
| `CHEST` | `uint8_t` estado, `uint8_t` sub-acción, `uint16_t` id del cofre, lista de `InventorySlot` del cofre, lista de `InventorySlot` del jugador, `string` mensaje |
| `MERCHANT` | `uint16_t` id del comerciante, `string` nombre, `string` saludo |
| `INVENTORY` | `uint8_t` estado, `uint8_t` sub-acción, `uint16_t` slot, [`uint16_t` x, `uint16_t` y si es `FURNITURE`], lista de `InventorySlot`, `string` mensaje |
| `BED` | `uint8_t` estado, `string` mensaje |
| `WARP` | `uint8_t` estado, `string` mensaje. Si sale bien, después llega el `MAP` de la zona nueva |
| `LOOT` | `uint8_t` estado, `uint16_t` id del ítem, lista de `InventorySlot` |
| `COMMUNITY_CENTER` | `uint8_t` estado, `uint8_t` sub-acción, `uint16_t` oro, lista de `InventorySlot`, `string` mensaje, lista de `Bundle` |
| `DECORATION` | `uint8_t` estado, `uint8_t` sub-acción, `uint16_t` id del mueble, lista de `InventorySlot`, `string` mensaje |

En `INVENTORY`, la sub-acción de la respuesta también puede ser `MINERAL_ROCK_HIT`, `MINERAL_DISCOVERED`, `CROP_WATERED` o `COW_MILKED`, para que el cliente reproduzca el sonido que corresponde.

### `CHAT` (4)

| Acción | Campos |
|---|---|
| `PLAYER_CHAT` | `uint8_t` estado, `uint8_t` modo, `uint16_t` remitente, `string` destinatario, `string` mensaje o error. Confirmación para el que escribió |
| `MERCHANT_CHAT` | `uint8_t` estado, `uint8_t` sub-acción (`MERCHANT_REPLY_CATALOG` si trae el catálogo), `uint16_t` id del comerciante, `uint16_t` oro, `string` mensaje, lista de `InventorySlot`, lista de `CatalogEntry` |

### `SETTINGS` (5)

| Acción | Campos |
|---|---|
| `MULTIPLAYER` | `uint8_t` estado, `string` código de invitación |
| `EXIT_GAME` | `uint8_t` estado. Es lo último que recibe el receiver del cliente antes de volver al lobby |

### `SERVER_IMPULSE` (6)

| Acción | Valor | Campos | Cuándo |
|---|---|---|---|
| `TIME_UPDATE` | 0 | `uint16_t` día, `uint8_t` hora, `uint8_t` minuto | Cada 10 minutos de juego y al empezar el día |
| `STATS_UPDATE` | 1 | `uint16_t` jugador, `uint16_t` vida, `uint16_t` energía, `uint16_t` oro, `bool` desmayado | Cuando cambian las estadísticas de un jugador |
| `CHAT_UPDATE` | 2 | `uint8_t` modo, `uint16_t` remitente, `string` nombre del remitente, `string` mensaje | Mensaje de otro jugador o aviso del juego (por ejemplo, que un jugador se unió o se desconectó, ver 4.8) |
| `ENTITY_UPDATE` | 3 | lista de `Entity` (sin skin) | Movimiento de jugadores, enemigos y animales |
| `LOOT_UPDATE` | 4 | lista de `Loot` | Todo lo que hay en el piso de la zona |
| `GIFT_OFFERED` | 5 | `uint16_t` quién regala, `string` su nombre, lista de `InventorySlot`, `string` mensaje | Alguien le ofrece un regalo |
| `GIFT_RESULT` | 6 | `uint8_t` estado, `uint8_t` cómo terminó, `string` el otro jugador, lista de `InventorySlot`, `string` mensaje | El regalo se aceptó, se rechazó, venció o se canceló |
| `INVENTORY_UPDATE` | 7 | lista de `InventorySlot` | Cambió el inventario sin que el jugador hiciera nada |
| `CENTER_COMPLETED` | 8 | `string` mensaje, lista de `Bundle`, `bool` multijugador, `uint16_t` día, lista de `string` participantes | Se completó el centro comunitario |
| `PLAYERS_LOCATION` | 9 | lista de `PlayerLocation` | Cada 6 ticks, a quienes tienen el mapa general abierto |
| `HINT_UPDATE` | 10 | `uint8_t` pista (`HINT_TALK`, `HINT_SLEEP`, `HINT_WARP`, ...) | Cambia lo que se puede hacer en el lugar donde está parado. `HINT_WARP` avisa que hay una salida a 2 baldosas o menos para usar con un click |

---

## 9. Tipos compuestos

Todos están definidos en `DtoCodec` (`common_src/dto_codec.cpp`).

| Tipo | Formato |
|---|---|
| `skin` | 6 capas de (`uint8_t` capa, `uint16_t` prenda), siempre 6 |
| `InventorySlot` | `uint16_t` ítem, `uint8_t` calidad, `uint8_t` cantidad |
| `Loot` | `uint16_t` id, `uint16_t` ítem, `uint8_t` calidad, `uint8_t` cantidad, `uint16_t` x, `uint16_t` y |
| `MapInfo` | `uint8_t` id, `string` nombre |
| `GameInfo` | `uint16_t` id, `string` nombre de la partida, `string` nombre del personaje, `skin`, `bool` multijugador |
| `PlayerLocation` | `uint16_t` jugador, `uint8_t` zona, `uint16_t` x, `uint16_t` y, `string` nombre, `skin` |
| `CatalogEntry` | `uint8_t` producto, `uint16_t` id, `uint8_t` compra o venta, `uint16_t` precio, `string` nombre |
| `Bundle` | `string` nombre, `string` premio, `string` nota, `bool` completo, lista de (`uint16_t` ítem, `uint8_t` calidad mínima, `string` etiqueta, `uint16_t` donado, `uint16_t` requerido) |

### `Entity`

Los campos dependen del tipo de entidad, para no mandar datos que no se usan:

| Campo | Tipo | Va en |
|---|---|---|
| id | `uint16_t` | todas |
| tipo | `uint8_t` | todas |
| x, y | `uint16_t`, `uint16_t` | todas |
| ancho, alto | `uint16_t`, `uint16_t` | cama, mueble, trampa |
| subtipo (`kind`) | `uint8_t` | monstruo, cultivo, animal, piedra, mueble, llama, trampa |
| regado | `bool` | cultivo |
| dirección, estado | `uint8_t`, `uint8_t` | todas |
| vida | `uint16_t` | todas |
| vida máxima | `uint16_t` | jugador, piedra |
| energía, energía máxima, oro | `uint16_t` × 3 | jugador |
| nombre | `string` | jugador |
| herramienta en mano, usos | `uint16_t`, `uint8_t` | jugador |
| `skin` | | jugador, solo en el estado de zona (no en `ENTITY_UPDATE`) |

Las salidas de la zona (`ENTITY_TYPE_WARP`) viajan en el estado de zona como entidades con solo los campos comunes: el id es su posición en la lista de warps de la zona y x, y es la baldosa en px. El cliente no las dibuja; sirven para que el click en una salida funcione igual que el click en un NPC y mande `INTERACT/WARP` con ese id.

---

## 10. Tests

El protocolo fue probado con **GoogleTest** sobre **sockets reales**. `ProtocolTest` (`tests/test_connection.{h,cpp}`) abre un socket de escucha en el puerto 18765, conecta un `ClientProtocol` y un `ServerProtocol`, y ofrece:

- `client_to_server(op)`: manda con el cliente y devuelve lo que reconstruye el servidor;
- `server_to_client(resp)`: lo mismo en la otra dirección.

| Archivo | Qué cubre |
|---|---|
| `session_admin_test.cpp` | Todos los mensajes del lobby; un mapa grande como `long_string`; dominio desconocido; que después de un error el flujo siga normal; mensajes seguidos sin mezclarse |
| `messages_test.cpp` | Cada mensaje de los demás dominios, en las dos direcciones. Un estado de zona con todos los tipos de entidad. Después de cada grupo manda un mensaje de control y verifica que llegue intacto: si el mensaje anterior dejó bytes sin leer o leyó de más, el de control llega roto y el test falla |
| `cheat_test.cpp` | Mensajes de cheats y su interpretación desde el chat |
| `gift_test.cpp` | Mensajes de regalos: ofrecer, aceptar o rechazar, y los avisos al otro jugador (`GIFT_OFFERED`, `GIFT_RESULT`) |
| `chest_test.cpp` | Mensajes de cofres: abrir, guardar y sacar, con la respuesta del cofre y del inventario, y los errores |
| `crop_test.cpp` | Parcelas en el estado de zona (cultivo, estado y riego) y la calidad de la cosecha en el inventario |
| `mineral_test.cpp` | Piedras en el estado de zona (mineral y golpes que faltan) |
| `test_connection.cpp` | Catálogo del comerciante, `ENTITY_UPDATE` con el nombre del jugador, confirmación del chat con el remitente y fin de partida con sets y participantes |

La lógica que arma mensajes para varios jugadores (regalos, chat, cofres, cultivos) devuelve las respuestas en vez de mandarlas, así que también se prueba sin red.

Se ejecutan con `./build/taller_tests`.

---

## 11. Decisiones de diseño

### Protocolo

- **Una respuesta llega solo a quien corresponde:** Las respuestas a un pedido van a quien lo hizo; los cambios que ven todos se mandan a los jugadores de la zona afectada o a todos los de la partida.
- **Un mensaje se manda entero o no se manda (buffer + `flush`):** Para que un error al armarlo no desincronice el socket.
- **Formato por dominio y acción, sin largo total:** Es más compacto, y los mensajes de control de los tests detectan cualquier diferencia entre lo que escribe un lado y lo que lee el otro.
- **El cliente no necesita los mapas:** Los recibe del servidor al entrar a una partida.
- **Volver al lobby reutiliza la conexión:** No hace falta reconectar ni volver a escribir la IP.
- **Reutilizar mensajes antes que agregar nuevos:** Los avisos de que un jugador se unió o se desconectó (ver 4.8) usan `SERVER_IMPULSE/CHAT_UPDATE`, que el cliente ya sabe mostrar.
- **Las salidas viajan como entidades:** El servidor manda las salidas de la zona como `ENTITY_TYPE_WARP` en el estado de zona. Así el click en una salida usa el mismo camino que el click en un NPC (`INTERACT/WARP` con el id), y el servidor sigue decidiendo qué salidas existen y si el jugador está cerca.

### Hilos

- **El mundo lo toca un solo hilo:** `GameWorld` y todo el modelo del juego los usa solo el `GameLoop` de su partida, así que no necesitan locks. Los demás hilos le hablan por la cola `incoming`.
- **El `GameLoop` nunca se bloquea:** Usa `try_pop` para los comandos y `try_push` para las respuestas. Un cliente que no lee sus mensajes se desconecta (ver 4.4) en vez de frenar a los demás.
- **Un receiver y un sender por cliente:** Leer y escribir en el socket bloquean. Separados, una respuesta lenta no impide recibir el siguiente mensaje, y el `GameLoop` nunca toca un socket.
- **Un orden de locks fijo:** `GamesManager` → `GameSession` → `ClientsManager`, y nunca se espera en una cola con un lock tomado. Por eso no puede haber deadlocks.
- **Las partidas guardadas no tienen hilo:** `GamesManager` solo conoce su encabezado (`stored_games`). El `GameLoop` arranca recién cuando alguien puede entrar (ver 4.1).
- **La partida se destruye fuera del lock:** El destructor de `GameSession` hace `join` del `GameLoop`, que guarda a disco. Hacerlo con el lock de `GamesManager` frenaría el lobby de todos. Mientras tanto, la partida queda en `closing`, que reserva su código (ver 4.5).
- **El OK de entrada sale antes que cualquier mensaje del juego:** `GameSession::add_player` encola la confirmación con el mapa antes de registrar la cola del jugador en `ClientsManager`. Así el cliente tiene el mapa antes de recibir el primer estado de zona.
- **El lobby del cliente no usa hilos:** `lobby_backend` manda un pedido y espera la respuesta, porque en el lobby el servidor contesta exactamente un mensaje por pedido. El sender y el receiver del cliente existen solo durante la partida.
