# Pendientes del cliente SDL

Lo que el server ya implementa y el cliente todavía no usa.

La capa de red del cliente ya está completa para todo esto: `client_serializer` y `client_deserializer` mandan y leen cada mensaje. Lo que falta está todo en `sdl_src/`: entrada en `input_handler`, manejo de respuestas en `output_handler`, estado en `game_state` y dibujo en los renders.

## Resumen

| # | Qué | Mensaje del server | Dónde se toca |
|---|-----|--------------------|---------------|
| 1 | Cambio de zona | `MAP / <zona>` | input, output, game_state, camera |
| 2 | Estados de los jugadores | `EntityDTO.state` en `MAP` | game_state, camera |
| 3 | Dormir (dar el OK) | `INTERACT / BED` | input, output |
| 4 | Avisos para todos | `SERVER_IMPULSE / CHAT_UPDATE` | output, ui |
| 5 | Desmayo | `SERVER_IMPULSE / STATS_UPDATE` | output, input, ui |
| 6 | Cambio de día | `TIME_UPDATE` + `STATS_UPDATE` + `MAP / HOME` | sale con 1, 2 y 5 |
| 7 | Oro e inventario | `MAP / <zona>` (`gold`, `items`) | output, game_state, ui |

---

## 1. Cambio de zona

**Server:** al recibir `{MAP, <zona>}` (`FARM`, `COMMUNITY_CENTER`, `MARKET`, `CAVE`, `HOME`), mueve al jugador al spawn de esa zona y les manda un snapshot a los que estaban en la zona vieja y a los de la nueva.

**Falta en el cliente:**
- No hay forma de pedir el cambio. Hace falta un disparador que haga `outgoing_queue.push({.domain = MAP, .action = <zona>})`, por ejemplo al llegar al borde del mapa o a una puerta.
- Al recibir `MAP`, el handler de `output_handler.cpp` solo usa `response.entities`. La zona viene en `response.action` y se ignora, así que el cliente no sabe qué mapa dibujar. Hay que guardarla en `GameState` para que `CameraRenderer` dibuje ese fondo.
- El server también puede **mudarte de zona sin que lo pidas**: al cambiar de día manda a todos a `HOME`. Por eso la zona tiene que salir siempre del snapshot y no de lo que pidió el cliente.

## 2. Estados de los jugadores (durmiendo / desmayado)

**Server:** cada `EntityDTO` de un snapshot trae `state`:
- `ENTITY_STATE_IDLE`
- `ENTITY_STATE_SLEEPING`: está en su cama y dio el OK
- `ENTITY_STATE_UNCONSCIOUS`: hp o energía en 0

**Falta en el cliente:** `GameState::update_world` descarta `entity.state`. Además, el `EntityRender.state` del cliente se usa para la dirección del sprite (`"down"`, `"right"`…). Conviene agregar un campo aparte a `EntityRender` para este estado, así no se pisa con la dirección, y que `CameraRenderer` dibuje un sprite distinto para dormido y para desmayado.

## 3. Dormir (dar el OK)

**Regla del juego:** acostarse es dar el OK para pasar al día siguiente. Cuando todos los conectados están durmiendo o desmayados, el día pasa y se autoguarda. Si alguien se mueve o cambia de zona, el server lo despierta y retira su OK.

**Server:** recibe `{INTERACT, BED}`, sin datos extra, y valida que el jugador esté en `HOME` y sobre su cama. Le responde **solo a él** con `INTERACT / BED`:
- `message` vacío: se acostó.
- `message` con texto: error, por ejemplo `"Tenes que estar en tu cama para dormir"`.

Esta respuesta no trae `status`: el éxito o el error se distinguen por `message`. También trae `hp`, `energy` y `gold`.

**Falta en el cliente:**
- En `input_handler.cpp` no hay tecla que mande `BED`. Hace falta una tecla de interacción (por ejemplo `E`) que abra un diálogo **"¿Dormir? → Ok"** y que recién al confirmar haga `push({.domain = INTERACT, .action = BED})`. No hace falta chequear la posición en el cliente, porque eso ya lo valida el server.
- En `output_handler.cpp`, atender `INTERACT / BED`: si `message` no está vacío, mostrarlo. Si está vacío, mostrar algo como *"Esperando a los demás… (moverte cancela)"*.

## 4. Avisos para todos

**Server:** manda `SERVER_IMPULSE / CHAT_UPDATE` por broadcast con `sender_name` y `message`. El texto ya viene armado:
- `"Lui se fue a dormir (1/3)"`
- `"Ana se desmayo (2/3)"`

El número cuenta a los que ya dieron el OK (durmiendo o desmayados) sobre el total de conectados.

**Falta en el cliente:** el handler de `SERVER_IMPULSE` solo atiende `TIME_UPDATE`. Hay que agregar la rama de `CHAT_UPDATE` y mostrar `response.message` en el chat o como cartel temporal. Es el mismo canal que va a usar el chat entre jugadores, así que conviene hacerlo pensando en eso.

## 5. Desmayo

**Server:** un jugador se desmaya cuando su hp o su energía llegan a 0. Cuando pasa:
- le manda `SERVER_IMPULSE / STATS_UPDATE` con `unconscious = true`;
- manda snapshot de su zona, donde aparece con `ENTITY_STATE_UNCONSCIOUS`;
- avisa a todos con `CHAT_UPDATE` ("X se desmayo").

Desde ese momento el server **ignora todas sus acciones** salvo chat y settings, hasta el día siguiente. Ahí aparece en su cama con la mitad de hp y energía.

**Falta en el cliente:** el handler de `SERVER_IMPULSE` ignora `STATS_UPDATE`. Hay que leer `response.unconscious`, mostrar "Te desmayaste" y no mandar movimientos ni interacciones, porque el server los descarta igual.

## 6. Cambio de día

No es una tarea aparte: si están 1, 2 y 5, ya funciona. Para que se entienda qué llega:

1. `SERVER_IMPULSE / TIME_UPDATE` con el día nuevo, a las 6:00. Esto ya se maneja.
2. `SERVER_IMPULSE / STATS_UPDATE` a cada jugador, con `unconscious = false` y los stats restaurados: completos si durmió, la mitad si se desmayó o lo agarraron las 2 am despierto.
3. `MAP / HOME` a todos, con cada jugador sobre su cama.

Lo importante es que el cliente salga del estado "desmayado" o "esperando a los demás" al recibir esto.

## 7. Oro e inventario

**Server:** cada snapshot `MAP` trae, además de las entidades, `gold` y `items` del jugador que lo recibe. Los `items` son una lista de `InventorySlotDTO`, cada uno con `item_id`, `quality` y `quantity`.

**Falta en el cliente:** el handler de `MAP` ignora `gold` y `items`. Hay que guardarlos en `GameState` y dibujarlos en el HUD (oro) y en la barra de inventario. Los ids de items están en `common_src/protocol_constants.h` (`ITEM_*`) y las calidades en `QUALITY_*`.

---

## Detalle aparte

`MAX_HP` y `MAX_ENERGY` en `sdl_src/sdl_constants.h` están fijos en 100, pero en el server salen de `config/server.toml` (`initial_hp`, `initial_energy`). Si alguien cambia el toml, las barras se dibujan mal. Además, el checklist pide que no haya valores mágicos.
