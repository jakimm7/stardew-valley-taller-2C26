# Protocolo: referencia para los gtests

Todo lo que viaja por el socket, mensaje por mensaje, con lo que tiene que llegar del otro
lado. Sacado de `client_serializer.cpp`, `server_deserializer.cpp`, `server_serializer.cpp`,
`client_deserializer.cpp` y `dto_codec.cpp`.

## 0. Antes de escribir tests: el target no compila hoy

1. **El nombre de la opcion no coincide.** `CMakeLists.txt` declara
   `option(TALLER_TESTS ...)` pero pregunta `if(TALLER_TEST)` (sin S). El bloque de tests
   nunca se configura. Hay que usar el mismo nombre en los dos lugares.
2. **El nombre del target no coincide.** El CMake raiz crea `taller_test`, pero
   `tests/CMakeLists.txt` hace `target_sources(taller_tests ...)` (con S).
3. **Los serializadores no estan en `taller_common`.** Los del cliente estan en
   `client_src/network/` y los del servidor en `server_src/network/`. El target de tests
   tiene que compilar esos `.cpp`:
   ```cmake
   target_sources(taller_test PRIVATE
       protocol_test.cpp
       ${PROJECT_SOURCE_DIR}/client_src/network/client_protocol.cpp
       ${PROJECT_SOURCE_DIR}/client_src/network/client_serializer.cpp
       ${PROJECT_SOURCE_DIR}/client_src/network/client_deserializer.cpp
       ${PROJECT_SOURCE_DIR}/server_src/network/server_protocol.cpp
       ${PROJECT_SOURCE_DIR}/server_src/network/server_serializer.cpp
       ${PROJECT_SOURCE_DIR}/server_src/network/server_deserializer.cpp)
   ```
4. Correr: `cmake --build build -j2 --target taller_test && ./build/taller_test`.

## 1. Como armar el test

`ClientProtocol` y `ServerProtocol` reciben un `Socket&&`, asi que el test levanta los dos
extremos de una conexion local y prueba **los objetos reales de cada lado**:

```cpp
#include <gtest/gtest.h>
#include <thread>

#include "../client_src/network/client_protocol.h"
#include "../server_src/network/server_protocol.h"
#include "protocol_constants.h"

using namespace Protocol_constants;

constexpr const char* TEST_PORT = "18765";

// Conecta un ClientProtocol con un ServerProtocol por localhost.
struct Connection {
    std::unique_ptr<ServerProtocol> server;
    std::unique_ptr<ClientProtocol> client;

    Connection() {
        Socket listener(TEST_PORT);
        std::thread connector([this]() {
            client = std::make_unique<ClientProtocol>(Socket("localhost", TEST_PORT));
        });
        server = std::make_unique<ServerProtocol>(listener.accept());
        connector.join();
    }
};
```

Hay dos tipos de test:

- **Ida y vuelta** (los de las tablas de abajo): mandar un DTO con un lado y comparar los
  campos que reconstruye el otro.
  ```cpp
  TEST(SessionAdmin, CreateGameLlegaAlServidor) {
      Connection c;
      OperationDTO sent{.domain = SESSION_ADMIN, .action = CREATE_GAME,
                        .game_name = "granja", .player_name = "jorge", .map_id = 3};
      c.client->send_operation(sent);
      OperationDTO got = c.server->receive_operation();
      EXPECT_EQ(got.domain, SESSION_ADMIN);
      EXPECT_EQ(got.action, CREATE_GAME);
      EXPECT_EQ(got.game_name, "granja");
      EXPECT_EQ(got.player_name, "jorge");
      EXPECT_EQ(got.map_id, 3);
      EXPECT_EQ(got.skin.size(), 6u);   // se completa a 6 capas (ver 2.2)
  }
  ```
- **Bytes exactos** (seccion 5): un `Protocol` crudo de un lado para verificar el
  formato byte por byte (orden, big endian, largos).

**Truco util:** despues de cada mensaje, mandar un mensaje "centinela" chico (por ejemplo
`MOVEMENT/UP`) y verificar que llega bien. Si el mensaje anterior escribio o leyo un byte
de mas o de menos, el centinela llega roto. Es la forma de detectar los desfasajes.

## 2. Tipos compartidos

### 2.1 Primitivos (`Protocol`)

| Tipo | En el cable |
|---|---|
| `uint8` | 1 byte |
| `uint16` | 2 bytes, big endian (`htons`) |
| `uint32` | 4 bytes, big endian (`htonl`) |
| `string` | `uint16` largo + bytes, sin `\0` |
| `long_string` | `uint32` largo + bytes |

Todos los mensajes empiezan con: `uint8 domain`, `uint8 action`, y despues el payload.

### 2.2 Compuestos (`DtoCodec`)

| Tipo | En el cable | Resultado esperado |
|---|---|---|
| **skin** | siempre 6 × (`uint8 layer_id`, `uint16 custo_id`) = 18 bytes, **sin contador** | Llegan siempre 6 capas. Si se mandan menos, las faltantes llegan como `layer_id = indice`, `custo_id = 0`. Si se mandan mas de 6, solo viajan las primeras 6. |
| **entities** | `uint16 count` + por entidad: `id u16`, `type u8`, `pos_x u16`, `pos_y u16`, [`width u16`, `height u16` solo BED], [`kind u8` solo MONSTER o SOIL], `direction u8`, `state u8`, `hp u16`, `energy u16`, [`max_hp u16`, `max_energy u16` solo PLAYER], `gold u16`, [skin solo PLAYER y `with_skin`] | Los campos condicionales que no viajan llegan en 0 (o vacios): `kind` de un PLAYER, `width` de un NPC, `max_hp` de un MONSTER, `skin` en ENTITY_UPDATE. |
| **items** | `uint16 count` + por item: `item_id u16`, `quality u8`, `quantity u8` | Igual a lo enviado. |
| **loot** | `uint16 count` + por drop: `loot_id u16`, `item_id u16`, `quality u8`, `quantity u8`, `pos_x u16`, `pos_y u16` | Igual a lo enviado. |
| **maps** | `uint16 count` + por mapa: `map_id u8`, `name string` | Igual a lo enviado. |
| **games** | `uint16 count` + por partida: `game_id u16`, `game_name string`, `players_count u8`, `char_name string`, skin, `is_multiplayer u8` | `unconscious` y `join_code` **no viajan** (llegan en sus valores por defecto). |

Tests sugeridos para los compuestos (con el `DtoCodec` de los dos lados):
- Listas vacias (`count = 0`).
- Una entidad de **cada tipo** (PLAYER, BED, NPC, MONSTER, SOIL), con y sin skin: es
  donde mas facil se rompe el formato.
- Skin con 0, 3, 6 y 8 capas.

## 3. Cliente → servidor (`OperationDTO`)

`ClientProtocol::send_operation` → `ServerProtocol::receive_operation`.
En "Llega" estan los campos que hay que comparar; el resto queda en su valor por defecto.

### SESSION_ADMIN (0)

| Accion | Payload | Llega |
|---|---|---|
| `CREATE_GAME` (0) | `game_name` str, `player_name` str, `map_id` u8, skin | `game_name`, `player_name`, `map_id`, `skin` (6 capas) |
| `JOIN_GAME` (1) | `join_code` str, `player_name` str, skin | `join_code`, `player_name`, `skin` |
| `LOAD_GAME` (2) | `target_id` u16 (game_id) | `target_id` |
| `EXIT_CLIENT` (3) | — | solo `domain` y `action` |
| `LIST_MAPS` (4) | — | solo `domain` y `action` |
| `LIST_GAMES` (5) | `player_name` str | `player_name` |

### MOVEMENT (1)

| Accion | Payload | Llega |
|---|---|---|
| `UP` (0), `DOWN` (1), `RIGHT` (2), `LEFT` (3) | — | `action` = la direccion |

### MAP (2)

| Accion | Payload | Llega |
|---|---|---|
| `FARM` (0), `COMMUNITY_CENTER` (1), `MARKET` (2), `CAVE` (3), `HOME` (4) | — | `action` = la zona |

### INTERACT (3)

| Accion | Payload | Llega |
|---|---|---|
| `INVENTORY` (6), sub `OBJECT` (0) | `sub_action` u8, `target_id` u16 (slot) | `sub_action = OBJECT`, `target_id`; `pos_x`/`pos_y` en 0 **aunque se hayan cargado** |
| `INVENTORY` (6), sub `FURNITURE` (1) | `sub_action` u8, `target_id` u16, `pos_x` u16, `pos_y` u16 | `sub_action = FURNITURE`, `target_id`, `pos_x`, `pos_y` |
| `BED` (9) | — | solo `domain` y `action` |
| `MERCHANT` (2) | `target_id` u16 (merchant_id) | `target_id` |
| `LOOT` (10) | `target_id` u16 (loot_id) | `target_id` |

### CHAT (4)

| Accion | Payload | Llega |
|---|---|---|
| `MERCHANT_CHAT` (0) | `target_id` u16, `message` str | `target_id`, `message` |
| `PLAYER_CHAT` (1), sub `PRIVATE_CHAT` (0) | `sub_action` u8, `message` str, `player_name` str (destinatario) | `sub_action`, `message`, `player_name` |
| `PLAYER_CHAT` (1), sub `PUBLIC_CHAT` (1) | `sub_action` u8, `message` str | `sub_action`, `message`, **`target_id = NONE_ID` (65535)** (lo pone el servidor) |
| `PLAYER_CHAT` (1), sub `CHEAT` (2) | `sub_action` u8, `message` str | igual que PUBLIC: `target_id = NONE_ID` |

### SETTINGS (5)

| Accion | Payload | Llega |
|---|---|---|
| `SOUND_CONTROL` (0), `MUSIC_CONTROL` (1) | `sub_action` u8 | `sub_action` |
| `MULTIPLAYER` (2) | — | solo `domain` y `action` |
| `EXIT_GAME` (3) | — | solo `domain` y `action` |

### Trucos provisorios

| Dominio / accion | Payload | Llega |
|---|---|---|
| `DECREASE_HP` (7) / `DECREASE_HP_ACT` (0) | — | solo `domain` y `action` |
| `DECREASE_ENERGY` (8) / `DECREASE_ENERGY_ACT` (1) | — | idem |
| `INCREASE_GOLD` (9) / `INCREASE_GOLD_ACT` (2) | — | idem |

## 4. Servidor → cliente (`ServerResponseDTO`)

`ServerProtocol::send_response` → `ClientProtocol::receive_operation_response`.

### SESSION_ADMIN (0)

| Accion | Payload | Llega |
|---|---|---|
| `CREATE_GAME`, `JOIN_GAME`, `LOAD_GAME` | `status` u8, `target_id` u16 (game_id), `actor_id` u16 (player_id), `map_id` u8, `message` str, skin, `map_data` **long_string** | todos esos campos. Probar con `map_data` de mas de 65.535 bytes y con `map_data` vacio (respuesta de error). |
| `LIST_MAPS` | maps | `maps` |
| `LIST_GAMES` | games | `games` |

`EXIT_CLIENT` no tiene respuesta: el servidor no tiene serializador para esa accion.

### MOVEMENT (1)

| Accion | Payload | Llega |
|---|---|---|
| `UP`, `DOWN`, `RIGHT`, `LEFT` | `status` u8, `pos_x` u16, `pos_y` u16, `energy` u16 | esos cuatro + `action` = la direccion |

### MAP (2)

| Accion | Payload | Llega |
|---|---|---|
| las 5 zonas | `hp` u16, `energy` u16, `gold` u16, entities **con skin**, items | esos campos; los PLAYER traen su skin |

### INTERACT (3)

| Accion | Payload | Llega |
|---|---|---|
| `MERCHANT` (2) | `target_id` u16, `sender_name` str, `message` str | esos tres. **No lleva `status`**: llega en 0. |
| `INVENTORY` (6), sub `OBJECT` | `status` u8, `sub_action` u8, `target_id` u16, items, `message` str | esos campos, `pos_x`/`pos_y` en 0 |
| `INVENTORY` (6), sub `FURNITURE` | `status`, `sub_action`, `target_id`, `pos_x` u16, `pos_y` u16, items, `message` | esos campos |
| `BED` (9) | `status` u8, `message` str | esos dos |
| `LOOT` (10) | `status` u8, `target_id` u16, items | esos tres |

### CHAT (4)

| Accion | Payload | Llega |
|---|---|---|
| `PLAYER_CHAT` (1) | `status` u8, `sub_action` u8, `receiver_name` str, `message` str | esos cuatro (`receiver_name` vacio si es publico) |
| `MERCHANT_CHAT` (0) | `status` u8, `target_id` u16, `gold` u16, `message` str, items | esos cinco |

### SETTINGS (5)

| Accion | Payload | Llega |
|---|---|---|
| `SOUND_CONTROL`, `MUSIC_CONTROL` | `status` u8, `sub_action` u8 | esos dos |
| `MULTIPLAYER` (2) | `status` u8, `join_code` str | esos dos |
| `EXIT_GAME` (3) | `status` u8 | `status` |

### SERVER_IMPULSE (6): solo servidor → cliente

| Accion | Payload | Llega |
|---|---|---|
| `TIME_UPDATE` (0) | `day` u16, `hour` u8, `minute` u8 | esos tres |
| `STATS_UPDATE` (1) | `actor_id` u16, `hp` u16, `energy` u16, `gold` u16, `unconscious` u8 | esos cinco (`unconscious` como bool; cualquier valor distinto de 0 es `true`) |
| `CHAT_UPDATE` (2) | `sub_action` u8, `sender_name` str, `message` str | esos tres |
| `ENTITY_UPDATE` (3) | entities **sin skin** | `entities`; los PLAYER llegan con `skin` vacia **aunque se haya cargado** |
| `LOOT_UPDATE` (5) | loot | `loot` |

### Trucos provisorios

| Dominio / accion | Payload | Llega |
|---|---|---|
| `DECREASE_HP` / `DECREASE_HP_ACT` | `hp` u16, `status` u8 | esos dos. **Ojo:** aca `status` va despues del valor, al reves que en los demas mensajes. |
| `DECREASE_ENERGY` / `DECREASE_ENERGY_ACT` | `energy` u16, `status` u8 | idem |
| `INCREASE_GOLD` / `INCREASE_GOLD_ACT` | `gold` u16, `status` u8 | idem |

## 5. Tests de bytes exactos (sugeridos)

Con un `Protocol` crudo del otro lado para leer byte a byte:

| Mensaje | Bytes esperados |
|---|---|
| `MOVEMENT/UP` (cliente) | `01 00` (2 bytes en total) |
| `SESSION_ADMIN/LOAD_GAME`, `target_id = 258` | `00 02 01 02` |
| `SESSION_ADMIN/LIST_GAMES`, `player_name = "ab"` | `00 05 00 02 61 62` |
| `SERVER_IMPULSE/TIME_UPDATE`, day 3, 6:30 | `06 00 00 03 06 1E` |
| `MOVEMENT/LEFT` (servidor), status 1, (300, 20), energia 90 | `01 03 01 01 2C 00 14 00 5A` |
| `CREATE_GAME` respuesta | `1+1 + 1 + 2 + 2 + 1 + (2+len msg) + 18 + (4+len map)` bytes |

## 6. Casos de error y borde

| Caso | Resultado esperado hoy |
|---|---|
| Dominio desconocido (por ejemplo 42) | `receive_*` tira `std::out_of_range` (de `unordered_map::at`) |
| Accion desconocida dentro de un dominio valido | `std::out_of_range` |
| `INVENTORY` con `sub_action` invalido, al mandar | `send_operation` tira `std::runtime_error("Objeto para interactuar invalido")` y **no manda nada** (descarta lo armado): el siguiente mensaje llega bien |
| `PLAYER_CHAT` con modo invalido, al mandar | `std::runtime_error("Modo de chat invalido")`, idem |
| Esos mismos sub_action invalidos llegando al servidor (armados a mano con `Protocol`) | `ServerProtocol::receive_operation` tira `std::runtime_error` |
| El otro extremo cierra el socket | `receive_*` tira `ConnectionClosed` |
| Strings vacios en cualquier campo `string` | llegan vacios y el mensaje siguiente no se desfasa |
| Valores limite: `uint16` en 0 y 65535 en ids y posiciones | llegan iguales |
| `send_string` con mas de 65.535 bytes | **Hoy es un bug**: manda el largo truncado y desfasa el stream. Cuando se arregle tiene que tirar excepcion. Es un buen test para dejar escrito (falla hasta que se corrija). |
| Varios mensajes seguidos sin leer | llegan todos y en orden |

## 7. Asimetrias: cosas que hoy no se pueden probar de ida y vuelta

| Mensaje | Problema |
|---|---|
| `INTERACT` `PLAYER` (0), `CHEST` (1), `CROP` (4), `PARCEL` (5), `MONSTER` (3), `COW` (7), `MINE` (8) | El servidor los sabe **leer**, pero el cliente no los sabe **mandar** (en `client_serializer.cpp` estan comentados). Solo se pueden probar armando los bytes a mano con `Protocol`. Ver formatos en `server_deserializer.cpp`. |
| `SERVER_IMPULSE/DAY_UPDATE` (4) | El cliente lo sabe leer (sin payload), pero el servidor no lo sabe mandar (esta comentado): `send_response` tiraria `std::out_of_range`. |
| `CHAT/OPEN_CHAT` (2) | La constante existe, pero no hay serializador ni deserializador de ningun lado. |
| `SESSION_ADMIN/EXIT_CLIENT` respuesta | No existe (no hace falta). |

Conviene decidir para cada uno: implementarlo de los dos lados o borrarlo. Mientras tanto,
un test por cada uno documenta que "esto no esta soportado".
