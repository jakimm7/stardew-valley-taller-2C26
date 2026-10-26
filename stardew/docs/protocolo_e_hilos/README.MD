# Comunicación cliente-servidor: protocolo e hilos

Documentación técnica de la capa de red del TP final (Stardew Valley reducido, Taller de Programación). Cubre el protocolo binario, los serializadores y deserializadores, y los hilos que mueven los mensajes entre el cliente y el servidor.

**Autor de esta parte:** Santiago Jakim

## Índice

- [Parte 1 — Los protocolos](#parte-1--los-protocolos)
- [Parte 2 — Serializadores y deserializadores](#parte-2--serializadores-y-deserializadores)
- [Parte 3 — Sender y receiver del cliente y del ClientHandler](#parte-3--sender-y-receiver-del-cliente-y-del-clienthandler)
- [Estado actual y pendientes](#estado-actual-y-pendientes)

# Parte 1 — Los protocolos

## 1.1 Introducción

Cliente y servidor se comunican por TCP con sockets bloqueantes, usando un protocolo binario propio. Cada mensaje es una operación del jugador (cliente → servidor) o una respuesta o actualización del juego (servidor → cliente).

Fuera de la capa de red, los mensajes son siempre DTO (`OperationDTO` y `ServerResponseDTO`). Ninguna otra parte del programa ve bytes: la interfaz y la lógica del juego producen y consumen DTO, y la capa de red los traduce.

## 1.2 Organización en capas

![Organización en capas de la comunicación](docs/img/capas.svg)

| Capa | Clase | Responsabilidad | No sabe |
| --- | --- | --- | --- |
| 4 · Hilos de red | `ClientSender`, `ClientReceiver`, `ServerSender`, `ServerReceiver` | Sacar DTO de una cola y enviarlos, o recibirlos y entregarlos | Cómo se codifica un mensaje |
| 3 · Protocolo de cada lado | `ClientProtocol`, `ServerProtocol` | Enviar o leer el byte de **dominio** y elegir el (de)serializador | Qué campos lleva cada acción |
| 2 · Serialización | `*_CS`, `*Response`, `*_SD`, `ServerSerializer` | Enviar o leer el byte de **acción** y los campos de esa acción | Cómo se transmite un entero |
| 1 · Protocolo base | `Protocol` | Enviar y recibir `uint8`, `uint16` y `string` | Nada del juego |
| 0 · Red | `Socket` | Mover bytes con `sendall` y `recvall` | El formato de los bytes |

Cada capa solo usa la de abajo. Enviar recorre las capas de arriba hacia abajo y recibir, de abajo hacia arriba.

## 1.3 Formato general de un mensaje

Todos los mensajes, en los dos sentidos, tienen la misma forma:

```
┌──────────────┬──────────────┬────────────────────────────────────┐
│ dominio (u8) │ acción (u8)  │ campos (dependen de dominio+acción) │
└──────────────┴──────────────┴────────────────────────────────────┘
```

No hay delimitadores ni largo total del mensaje. El receptor lee el dominio, después la acción, y con eso ya sabe exactamente qué campos siguen y de qué tipo. Los campos de largo variable (strings y listas) llevan su largo adelante.

## 1.4 Tipos de datos y codificación

| Tipo | Bytes | Codificación |
| --- | --- | --- |
| `u8` | 1 | Tal cual. |
| `u16` | 2 | Big endian (orden de red): `htons` al enviar, `ntohs` al recibir. |
| `string` | 2 + n | Largo `n` como `u16` y después los `n` bytes, sin `\0`. Máximo 65535 bytes. |
| `lista<T>` | 2 + … | Cantidad como `u16` y después cada elemento `T`. |
| `Entity` | 8 | `entity_id u16`, `type u8`, `pos_x u16`, `pos_y u16`, `direction u8`, `state u8`. |
| `Item` | 3 | `item_id u16`, `quantity u8`. |

Se usa big endian porque cliente y servidor pueden correr en máquinas con distinta endianness, y el orden de red es la convención estándar. Los structs nunca se envían con un `send(&dto, sizeof dto)`: el padding, la endianness y los `std::string` (que internamente son punteros) harían que los bytes no signifiquen lo mismo del otro lado.

## 1.5 Dominios y acciones

Los valores salen de `protocol_constants.h` (namespace `Protocol_constants`). Una acción agrupa cosas que el jugador hace sobre un mismo tipo de objeto, y el dominio agrupa acciones relacionadas. Así cada dominio tiene su propio serializador.

| Valor | Dominio | Acciones |
| --- | --- | --- |
| 0 | `SESSION_ADMIN` | `CREATE_GAME`=0, `JOIN_GAME`=1, `LOAD_GAME`=2, `EXIT_CLIENT`=3, `LIST_MAPS`=4, `LIST_GAMES`=5 |
| 1 | `MOVEMENT` | `UP`=0, `DOWN`=1, `RIGHT`=2, `LEFT`=3 |
| 2 | `MAP` | `FARM`=0, `COMMUNITY_CENTER`=1, `MARKET`=2, `CAVE`=3, `HOME`=4 |
| 3 | `INTERACT` | `PLAYER`=0, `CHEST`=1, `MERCHANT`=2, `MONSTER`=3, `CROP`=4, `PARCEL`=5, `INVENTORY`=6, `COW`=7, `MINE`=8, `BED`=9 |
| 4 | `CHAT` | `MERCHANT_CHAT`=0, `PLAYER_CHAT`=1 |
| 5 | `SETTINGS` | `SOUND_CONTROL`=0, `MUSIC_CONTROL`=1, `MULTIPLAYER`=2, `EXIT_GAME`=3 |

Valores de las sub-acciones (`sub_action`):

| Contexto | Valores |
| --- | --- |
| Modo de `PLAYER_CHAT` | `PRIVATE_CHAT`=0, `PUBLIC_CHAT`=1, `CHEAT`=2 |
| Tipo de objeto en `INVENTORY` | `OBJECT`=0, `FURNITURE`=1 |
| Modo de `PARCEL` | `TILL`=0 (labrar), `CULTIVATE`=1 |
| Id inexistente | `NONE_ID` = 65535 (`UINT16_MAX`) |

## 1.6 Mensajes cliente → servidor

Después de `[dominio][acción]` vienen estos campos, en este orden. La columna "Campo del DTO" indica de qué campo de `OperationDTO` sale cada valor.

**SESSION_ADMIN (0)**

| Acción | Campos | Campo del DTO |
| --- | --- | --- |
| `CREATE_GAME` | `string` nombre de la partida, `string` nombre del jugador, `u8` mapa | `game_name`, `player_name`, `map_id` |
| `JOIN_GAME` | `string` código, `string` nombre del jugador | `join_code`, `player_name` |
| `LOAD_GAME` | `u16` id de la partida | `target_id` |
| `EXIT_CLIENT` | — | — |
| `LIST_MAPS` | — | — |
| `LIST_GAMES` | `string` nombre del jugador | `player_name` |

**MOVEMENT (1) y MAP (2):** ninguna acción lleva campos. La acción misma es la dirección o el mapa destino.

**INTERACT (3)**

| Acción | Campos | Campo del DTO |
| --- | --- | --- |
| `MERCHANT`, `MONSTER`, `COW`, `MINE` | `u16` id del objetivo | `target_id` |
| `PLAYER`, `CROP` | `u8` sub-acción, `u16` id del objetivo | `sub_action`, `target_id` |
| `CHEST` | `u8` sub-acción, `u16` id del objeto, `u16` id del cofre, `u8` cantidad | `sub_action`, `target_id`, `sub_target_id`, `moved_quantity` |
| `PARCEL` | `u8` modo, `u16` id de la parcela, y si el modo es `CULTIVATE`: `u8` id de la semilla | `sub_action`, `target_id`, `sub_target_id` |
| `INVENTORY` | `u8` tipo, `u16` id del objeto, y si el tipo es `FURNITURE`: `u16` x, `u16` y | `sub_action`, `target_id`, `pos_x`, `pos_y` |
| `BED` | — | — |

**CHAT (4)**

| Acción | Campos | Campo del DTO |
| --- | --- | --- |
| `MERCHANT_CHAT` | `u16` id del comerciante, `string` mensaje | `target_id`, `message` |
| `PLAYER_CHAT` | `u8` modo, `string` mensaje, y si el modo es `PRIVATE_CHAT`: `u16` id del destinatario | `sub_action`, `message`, `target_id` |

En un chat público o un cheat, el servidor completa `target_id = NONE_ID`.

**SETTINGS (5)**

| Acción | Campos | Campo del DTO |
| --- | --- | --- |
| `SOUND_CONTROL`, `MUSIC_CONTROL` | `u8` valor | `sub_action` |
| `MULTIPLAYER`, `EXIT_GAME` | — | — |

## 1.7 Mensajes servidor → cliente

Después de `[dominio][acción]` vienen estos campos. La columna "Estado" indica si los dos lados ya implementan el formato.

**SESSION_ADMIN (0)**

| Acción | Campos | Campo del DTO | Estado |
| --- | --- | --- | --- |
| `CREATE_GAME`, `JOIN_GAME`, `LOAD_GAME` | `u8` estado, `u16` id de la partida, `u16` id del jugador, `u8` mapa, `string` mensaje | `status`, `target_id`, `actor_id`, `map_id`, `message` | ✅ |
| `LIST_MAPS` | `lista<{u8 id, string nombre}>` | `maps` | ✅ |
| `LIST_GAMES` | `lista<{u16 id, string nombre, u8 jugadores}>` | `games` | ✅ |

**MOVEMENT (1)**

| Acción | Campos | Campo del DTO | Estado |
| --- | --- | --- | --- |
| `UP`, `DOWN`, `RIGHT`, `LEFT` | `u16` id del jugador que se movió, `u16` x, `u16` y, `u16` energía | `actor_id`, `pos_x`, `pos_y`, `energy` | ✅ |

**MAP (2)**

| Acción | Campos | Campo del DTO | Estado |
| --- | --- | --- | --- |
| Los 5 mapas | `u16` vida, `u16` energía, `u16` oro, `lista<Entity>`, `lista<Item>` | `hp`, `energy`, `gold`, `entities`, `items` | ✅ |

**INTERACT (3):** el cliente ya los lee, pero el servidor todavía no los envía (ver [pendientes](#estado-actual-y-pendientes)).

| Acción | Campos | Campo del DTO |
| --- | --- | --- |
| `PLAYER` | `u8` estado, `u8` sub-acción, `u16` objetivo, `string` mensaje, `lista<Item>` | `status`, `sub_action`, `target_id`, `message`, `items` |
| `CHEST` | `u8` estado, `u8` sub-acción, `u16` id del cofre, `lista<Item>` | `status`, `sub_action`, `target_id`, `items` |
| `MERCHANT` | `u16` id del comerciante, `string` nombre, `string` mensaje | `target_id`, `sender_name`, `message` |
| `MONSTER` | `u16` id del monstruo, `u16` vida, `u16` energía, `lista<Entity>` | `target_id`, `hp`, `energy`, `entities` |
| `CROP`, `PARCEL`, `COW`, `MINE` | `u8` estado, `u8` sub-acción, `u16` objetivo, `u16` energía, `lista<Item>` | `status`, `sub_action`, `target_id`, `energy`, `items` |
| `INVENTORY` | `u8` estado, `u8` tipo, `u16` objeto, si es `FURNITURE`: `u16` x, `u16` y, y `lista<Item>` | `status`, `sub_action`, `target_id`, `pos_x`, `pos_y`, `items` |
| `BED` | `u16` vida, `u16` energía, `u16` oro, `string` mensaje | `hp`, `energy`, `gold`, `message` |

**CHAT (4):** el cliente ya los lee, pero el servidor todavía no los envía.

| Acción | Campos | Campo del DTO |
| --- | --- | --- |
| `MERCHANT_CHAT` | `u8` estado, `u16` id del comerciante, `u16` oro, `string` mensaje, `lista<Item>` | `status`, `target_id`, `gold`, `message`, `items` |
| `PLAYER_CHAT` | `u8` modo, `u16` destinatario, `string` remitente, `string` mensaje | `sub_action`, `target_id`, `sender_name`, `message` |

**SETTINGS (5)**

| Acción | Campos | Campo del DTO | Estado |
| --- | --- | --- | --- |
| `SOUND_CONTROL`, `MUSIC_CONTROL` | `u8` estado, `u8` valor | `status`, `sub_action` | ✅ |
| `MULTIPLAYER` | `u8` estado, `string` código para unirse | `status`, `join_code` | ✅ |
| `EXIT_GAME` | `u8` estado | `status` | ✅ |

## 1.8 Códigos de estado

| Valor | Constante | Significado |
| --- | --- | --- |
| 0 | `STATUS_ERROR` | La operación no se pudo hacer (mapa inválido, código inexistente, partida no multijugador, etc.). El detalle va en `message` cuando la respuesta lo incluye. |
| 1 | `STATUS_OK` | La operación se hizo. |

Las respuestas que llevan estado son: crear, unirse y cargar partida; `SETTINGS`; y, en `INTERACT` y `CHAT`, las que tienen un campo `u8` estado en la tabla 1.7.

## 1.9 Clase `Protocol`

Es la capa base y la comparten cliente y servidor.

- **Construcción:** recibe un `Socket&&` y pasa a ser su dueño. La copia está borrada; como declarar la copia suprime el movimiento implícito, tampoco se puede mover.
- **Métodos:** `send_uint8`/`receive_uint8`, `send_uint16`/`receive_uint16`, `send_string`/`receive_string` y `shutdown()`.
- **Detección de cierre:** si `sendall` o `recvall` mueven menos bytes de los pedidos, lanza `ConnectionClosed`. Así se detecta que el otro lado cerró la conexión.

## 1.10 `ClientProtocol`

- **Miembros:** un `Protocol` y dos mapas, `dominio → unique_ptr<ClientSerializer>` y `dominio → unique_ptr<ClientDeserializer>`. Se crean una sola vez, en el constructor, uno por dominio.
- **`send_operation(dto)`:** envía `dto.domain` y llama a `serializers.at(dto.domain)->serialize(dto)`.
- **`receive_operation_response()`:** lee el dominio y devuelve `deserializers.at(dominio)->deserialize()`.
- **`shutdown()`:** delega en `Protocol::shutdown()`.
- **Uso desde dos hilos:** el `ClientSender` solo llama a `send_operation` y el `ClientReceiver` solo a `receive_operation_response`. Usan sentidos distintos del socket y objetos distintos (serializadores contra deserializadores), así que no comparten estado mutable y no hace falta un mutex.
- Se usa `unique_ptr` porque los (de)serializadores son polimórficos y el protocolo es su único dueño.

## 1.11 `ServerProtocol`

Es el espejo de `ClientProtocol`:

- **Miembros:** un `Protocol`, un `ServerSerializer` y un mapa `dominio → unique_ptr<ServerDeserializer>`.
- **`receive_operation()`:** lee el dominio y delega al deserializador `*_SD` correspondiente.
- **`send_response(response)`:** envía `response.domain` y llama a `serializer.serialize(response)`.
- **`shutdown()`:** lo usa `ClientHandler::kill()` para destrabar al `ServerReceiver`, que está bloqueado en `recv`.
- **Uso desde dos hilos:** igual que en el cliente, el `ServerReceiver` solo lee y el `ServerSender` solo escribe.

## 1.13 Decisiones de diseño del protocolo

| Decisión | Alternativa descartada | Motivo |
| --- | --- | --- |
| Protocolo binario con campos de tamaño fijo | Texto (JSON o líneas) | Mensajes más chicos y sin parseo; lo pide la consigna. |
| El byte de dominio lo envía y lee `ClientProtocol`/`ServerProtocol` | Que lo maneje cada serializador | El protocolo necesita el dominio para elegir el serializador. Así queda simétrico: el protocolo maneja el dominio y el serializador, la acción. |
| Dos niveles, dominio y acción | Un único código de mensaje | Agrupa las acciones por dominio, y cada dominio tiene su propia clase. |
| DTO planos para todos los mensajes de cada sentido | Enviar objetos del modelo | Desacopla el formato de red del modelo del juego. |
| Largo adelante en strings y listas | Terminadores (`\0`) | El receptor sabe cuánto leer sin recorrer byte por byte. |
| Big endian | Orden nativo | Portabilidad entre arquitecturas. |

---

# Parte 2 — Serializadores y deserializadores

## 2.1 Rol dentro de la arquitectura

Están entre el protocolo de cada lado (capa 3) y `Protocol` (capa 1), y traducen entre DTO y bytes. Cuando se los llama, el byte de dominio ya se envió o ya se leyó. Cada uno se encarga de **la acción y sus campos**.

- **Serializar:** reciben un DTO y envían la acción y los campos que corresponden.
- **Deserializar:** leen la acción y los campos, y devuelven el DTO armado.

No son dueños del `Protocol`: lo reciben por referencia del protocolo de su lado, que sí es su dueño.

## 2.3 Diagrama de clases

```mermaid
classDiagram
    direction LR
    class Protocol {
        -Socket socket
        +send_uint8(u8)
        +send_uint16(u16)
        +send_string(string)
        +receive_uint8() u8
        +receive_uint16() u16
        +receive_string() string
        +shutdown()
    }
    class ClientSerializer {
        #Protocol& protocol
        #unordered_map~u8, Handler~ actionDispatcher
        #send_2_strings(s1, s2)
        #send_3_bytes(u8, u16)
        +serialize(OperationDTO)
    }
    class ClientDeserializer {
        #Protocol& protocol
        #unordered_map~u8, Handler~ actionDispatcher
        #receive_entities() vector~EntityDTO~
        #receive_items() vector~InventorySlotDTO~
        +deserialize() ServerResponseDTO
    }
    class ServerDeserializer {
        #Protocol& protocol
        #unordered_map~u8, Handler~ actionDispatcher
        #build_2_bytes_dto(domain, action) OperationDTO
        +deserialize() OperationDTO
    }
    class ServerSerializer {
        -Protocol& protocol
        +serialize(ServerResponseDTO)
    }
    class ClientProtocol
    class ServerProtocol

    ClientSerializer <|-- SessionAdmin_CS
    ClientSerializer <|-- Movement_CS
    ClientSerializer <|-- Map_CS
    ClientSerializer <|-- Interact_CS
    ClientSerializer <|-- Chat_CS
    ClientSerializer <|-- Settings_CS

    ClientDeserializer <|-- SesionAdminResponse
    ClientDeserializer <|-- MovementResponse
    ClientDeserializer <|-- MapResponse
    ClientDeserializer <|-- InteractResponse
    ClientDeserializer <|-- ChatResponse
    ClientDeserializer <|-- SettingsResponse

    ServerDeserializer <|-- SessionAdmin_SD
    ServerDeserializer <|-- Movement_SD
    ServerDeserializer <|-- Map_SD
    ServerDeserializer <|-- Interact_SD
    ServerDeserializer <|-- Chat_SD
    ServerDeserializer <|-- Settings_SD

    ClientProtocol *-- Protocol
    ClientProtocol *-- "6" ClientSerializer
    ClientProtocol *-- "6" ClientDeserializer
    ServerProtocol *-- Protocol
    ServerProtocol *-- ServerSerializer
    ServerProtocol *-- "6" ServerDeserializer
    ClientSerializer ..> Protocol : usa
    ClientDeserializer ..> Protocol : usa
    ServerDeserializer ..> Protocol : usa
    ServerSerializer ..> Protocol : usa
```

## 2.4 Patrón de despacho por mapa

Cada clase por dominio carga en su constructor un `std::unordered_map<uint8_t, Handler>` (`actionDispatcher`) que asocia cada acción con una lambda:

| Rol | `Handler` |
| --- | --- |
| Serializador del cliente | `std::function<void(const OperationDTO&)>` |
| Deserializador del servidor | `std::function<OperationDTO()>` |
| Deserializador del cliente | `std::function<ServerResponseDTO()>` |

El método público de la clase base es siempre el mismo:

- **Acciones con el mismo formato** se registran juntas en un `for` sobre una lista de acciones. Por ejemplo, las cuatro direcciones o `CREATE_GAME`, `JOIN_GAME` y `LOAD_GAME` en la respuesta.
- **Las lambdas capturan `this`** para usar `this->protocol` y los métodos auxiliares de la base. Las que necesitan saber qué acción atienden, porque comparten código, capturan también la acción.
- **Por qué un mapa y no un `switch`:** agregar una acción es agregar una entrada en el constructor de su dominio, sin tocar un `switch` central. Cada dominio queda encapsulado en su propia clase.

## 2.6 Clases por dominio

Los formatos de cada acción están en las tablas [1.6](#16-mensajes-cliente--servidor) y [1.7](#17-mensajes-servidor--cliente). Acá van solo las particularidades de cada dominio.

### 2.6.1 Sesión y lobby (`SessionAdmin_CS`, `SessionAdmin_SD`, `SesionAdminResponse`)

- `EXIT_CLIENT` y `LIST_MAPS` registran una lambda vacía: solo viaja `[dominio][acción]`.
- `LOAD_GAME` usa `build_2_bytes_dto` del lado del servidor.
- En la respuesta, `CREATE_GAME`, `JOIN_GAME` y `LOAD_GAME` comparten formato y se registran en un `for`.

### 2.6.2 Movimiento (`Movement_CS`, `Movement_SD`, `MovementResponse`)

- La operación no lleva campos: la acción ya es la dirección.
- La respuesta incluye `actor_id` para que cada cliente sepa qué jugador se movió, incluido el propio.

### 2.6.3 Mapa (`Map_CS`, `Map_SD`, `MapResponse`)

- La operación no lleva campos.
- La respuesta es la más grande: incluye las estadísticas del jugador y las listas de entidades e ítems (snapshot del mapa).

### 2.6.4 Interacción (`Interact_CS`, `Interact_SD`, `InteractResponse`)

Es el dominio con más variantes:

- `MERCHANT`, `MONSTER`, `COW` y `MINE` solo envían el id del objetivo. `PLAYER` y `CROP` envían además la sub-acción.
- **Campos condicionales:** en `PARCEL`, el id de la semilla se envía solo si el modo es `CULTIVATE`. En `INVENTORY`, la posición se envía solo si el tipo es `FURNITURE`. El deserializador lee la sub-acción y decide con un `switch` qué campos leer.
- Una sub-acción desconocida lanza `std::runtime_error` en el serializador del cliente y en el deserializador del servidor.

### 2.6.5 Chat (`Chat_CS`, `Chat_SD`, `ChatResponse`)

- En `PLAYER_CHAT`, el id del destinatario viaja solo si el modo es `PRIVATE_CHAT`. Para `PUBLIC_CHAT` y `CHEAT`, el servidor completa `target_id = NONE_ID`.
- Un modo desconocido lanza `std::runtime_error`.

### 2.6.6 Configuración (`Settings_CS`, `Settings_SD`, `SettingsResponse`)

- `SOUND_CONTROL` y `MUSIC_CONTROL` envían un valor en `sub_action`.
- `MULTIPLAYER` y `EXIT_GAME` no llevan campos.
- La respuesta de `MULTIPLAYER` trae el `join_code` que otros jugadores usan en `JOIN_GAME`.

### 2.6.7 `ServerSerializer`

A diferencia de las otras tres familias, es **una sola clase** que despacha con un `switch` por dominio y otro por acción (`serialize_session`, `serialize_movement`, `serialize_map`, `serialize_settings`). Cada `case` envía también el byte de acción. Los bytes que produce son los de la tabla 1.7. Un dominio o acción no soportado lanza `std::invalid_argument`.

## 2.8 Precondiciones y manejo de errores

# Parte 3 — Sender y receiver del cliente y del ClientHandler

## 3.1 Modelo de hilos

Los sockets son bloqueantes: un hilo bloqueado en `recv` no puede enviar. Por eso cada punta de la conexión tiene **un hilo que solo envía y otro que solo recibe**. Entre hilos solo se pasan DTO por colas bloqueantes (`Queue<T>` de la cátedra).

```mermaid
flowchart LR
    subgraph Cliente
        UI["UI loop<br/>(hilo principal)"]
        OQ[["Cola de salida<br/>Queue&lt;OperationDTO&gt;"]]
        CS["ClientSender"]
        CR["ClientReceiver"]
        IQ[["Cola de entrada<br/>Queue&lt;ServerResponseDTO&gt;"]]
        UI -->|push| OQ -->|pop| CS
        CR -->|push| IQ -->|try_pop| UI
    end

    subgraph Servidor
        subgraph CH["ClientHandler (uno por cliente)"]
            SR["ServerReceiver<br/>+ LobbyHandler"]
            SS["ServerSender"]
            EQ[["exit_queue<br/>Queue&lt;ServerResponseDTO&gt;"]]
        end
        subgraph GS["GameSession (una por partida)"]
            CQ[["Cola de la partida<br/>Queue&lt;PlayerOperation&gt;"]]
            GL["Game loop"]
            CM["ClientsManager"]
        end
        SR -->|"push_command"| CQ -->|try_pop| GL --> CM
        CM -->|try_push| EQ
        SR -->|"respuestas del lobby y de SETTINGS"| EQ
        EQ -->|pop| SS
    end

    CS ==>|socket| SR
    SS ==>|socket| CR
```

| Lado | Hilos |
| --- | --- |
| Cliente | 3: UI loop, `ClientSender` y `ClientReceiver`. |
| Servidor | 2 + 2N + M: hilo principal, `Acceptor`, un `ServerSender` y un `ServerReceiver` por cliente, y un game loop por partida. |

## 3.2 Colas de comunicación

| Cola | Tipo | Escribe | Lee |
| --- | --- | --- | --- |
| Salida del cliente | `Queue<OperationDTO>` | UI loop (`push`) | `ClientSender` (`pop`, bloqueante) |
| Entrada del cliente | `Queue<ServerResponseDTO>` | `ClientReceiver` (`push`) | UI loop (`try_pop`, no bloquea) |
| Partida | `Queue<PlayerOperation>` | `ServerReceiver` de cada jugador (`push_command`) | game loop (`try_pop`) |
| Salida de cada cliente (`exit_queue`) | `Queue<ServerResponseDTO>` | `LobbyHandler` y `ServerReceiver` (`push`); `ClientsManager` (`try_push`) | `ServerSender` (`pop`, bloqueante) |

- **Los que solo esperan trabajo bloquean.** Los senders usan `pop` porque no tienen nada que hacer hasta que llega un mensaje.
- **Los que tienen que seguir avanzando no bloquean.** La UI tiene que dibujar y el game loop tiene que avanzar el tiempo del juego aunque no llegue nada, así que usan `try_pop`.
- **Hacia los clientes, `try_push`.** El `ClientsManager` envía a todos los jugadores con `try_push` para que un cliente lento no frene la partida de los demás. Ese cliente pierde un snapshot, pero el próximo trae el estado completo.

`PlayerOperation` (`player_operation.h`) es el par `{player_id, OperationDTO}`. El game loop necesita saber de qué jugador viene cada operación, y el `player_id` lo conoce solo el receiver.

## 3.3 Lado cliente

### 3.3.1 `ClientSender`

```cpp
while (should_keep_running()) {
    OperationDTO operation_dto = exit_queue.pop();
    protocol_client.send_operation(operation_dto);
}
```

- **Recibe:** `ClientProtocol&` y la cola de salida (`Queue<OperationDTO>&`). No es dueño de ninguno.
- **Se bloquea en:** `exit_queue.pop()`.
- **Termina cuando:**
    - la cola se cierra: `pop` lanza `ClosedQueue`;
    - el servidor se cae: `send` lanza `ConnectionClosed`;
    - en cualquier otro caso, el `catch (std::exception&)` imprime el error.

### 3.3.2 `ClientReceiver`

```cpp
while (should_keep_running()) {
    entry_queue.push(protocol_client.receive_operation_response());
}
// al salir, siempre:
entry_queue.close();
```

- **Recibe:** `ClientProtocol&` y la cola de entrada.
- **Se bloquea en:** `recv`, dentro de `receive_operation_response()`.
- **Termina cuando:** el servidor cierra la conexión (`ConnectionClosed`) o hay un error inesperado.
- **Cierra la cola de entrada al terminar, y es el único que la cierra.** Así la UI se entera de que se perdió la conexión: un `try_pop` sobre la cola cerrada y vacía lanza `ClosedQueue`. Si la cola ya estaba cerrada, el `runtime_error` se ignora.

### 3.3.3 Interacción con el loop de la interfaz

La UI corre a 30 FPS. En cada vuelta:

1. hace `push` en la cola de salida de las operaciones que generó el input;
2. hace `try_pop` de la cola de entrada hasta vaciarla y aplica las respuestas;
3. dibuja.

Nunca toca el socket ni se bloquea esperando al servidor.

## 3.4 Lado servidor

### 3.4.1 `ClientHandler`

Representa una conexión. **No es un hilo:** es el dueño de todo lo que pertenece a ese cliente y coordina sus dos hilos.

```cpp
ServerProtocol protocol;              // 1
Queue<ServerResponseDTO> exit_queue;  // 2
ServerSender sender;                  // 3: usa 1 y 2
ServerReceiver receiver;              // 4: usa 1 y 2
bool started;
bool killed;
```

- **El orden de declaración importa.** En C++ los miembros se construyen en el orden en que están declarados y se destruyen en el orden inverso. `sender` y `receiver` guardan referencias a `protocol` y `exit_queue`, así que esos dos tienen que construirse antes y destruirse después.
- **`start()`** arranca el sender y el receiver.
- **`kill()`** hace el cierre ordenado (ver 3.6). Es idempotente.
- **`is_dead()`** devuelve `!receiver.is_alive()`. Se mira el receiver porque es el que detecta que el cliente se fue.
- **El destructor** llama a `kill()` dentro de un `try { } catch (...) { }`: desde C++11 los destructores son `noexcept`, así que si se escapara una excepción el programa terminaría con `std::terminate`.
- **Copia y movimiento borrados:** tiene hilos en ejecución que guardan referencias a sus propios miembros.
- **Por qué no es un hilo:** no tiene trabajo propio que hacer en un loop. Hacerlo hilo agregaría un tercer hilo por cliente sin ningún beneficio.

### 3.4.2 `ServerReceiver`

- **Miembros:**
    - `ServerProtocol&` y `responses_queue` (la `exit_queue`);
    - `client_id`, que se usa solo en los logs;
    - un `LobbyHandler lobby`;
    - `GameSession* session` (`nullptr` mientras está en el lobby) y `player_id`.
- **Loop:** `handle(protocol.receive_operation())`.
- **`handle` según el estado:**

| Estado | Operación | Qué hace |
| --- | --- | --- |
| En partida | `SETTINGS/MULTIPLAYER` | `session->enable_multiplayer()` y responde con el `join_code`. |
| En partida | `SETTINGS/EXIT_GAME` | `leave_game()` y responde OK. |
| En partida | `SETTINGS/SOUND_CONTROL` o `MUSIC_CONTROL` | Responde OK repitiendo el valor. |
| En partida | Cualquier otra | `session->push_command(PlayerOperation{player_id, op})`. |
| En lobby | `SESSION_ADMIN/EXIT_CLIENT` | `stop()`: termina el loop. |
| En lobby | Cualquier otra | `lobby.handle(op)`. Si devuelve un `JoinedGame`, guarda `session` y `player_id`. |

- **Al terminar `run()`:** si todavía estaba en una partida, llama a `leave_game()` dentro de un `try`. Esto cubre la desconexión sin pasar por "salir".
- **`session` es un puntero crudo que no es dueño.** La partida pertenece al `GamesManager`. Es un puntero y no una referencia porque puede ser nulo y cambia durante la vida del receiver.

### 3.4.3 `LobbyHandler`

Resuelve todo lo que pasa antes de entrar a una partida: interpreta solo los mensajes de `SESSION_ADMIN`. Es un miembro del receiver, lo usa solo ese receiver y corre en su hilo.

```cpp
struct JoinedGame { GameSession* session; uint16_t player_id; };
std::optional<JoinedGame> handle(const OperationDTO& op);
```

- **Miembros:** `GamesManager& games`, `Queue<ServerResponseDTO>& responses_queue` (la `exit_queue` del cliente) y `std::string player_name`.
- **Antes de despachar,** si el mensaje trae `player_name` no vacío, lo guarda. Así `LOAD_GAME`, que no trae nombre, usa el último recibido.
- **Mensajes que no son de `SESSION_ADMIN`** se ignoran mientras el jugador está en el lobby: se devuelve `std::nullopt` sin responder.

| Acción | Llama a | Resultado |
| --- | --- | --- |
| `LIST_MAPS` | `games.list_maps()` | Responde la lista con `STATUS_OK`. Sigue en el lobby. |
| `LIST_GAMES` | `games.list_games(player_name)` | Responde la lista con `STATUS_OK`. Sigue en el lobby. |
| `CREATE_GAME` | `games.is_valid_map(map_id)` y `games.create_game(game_name, map_id)` | Entra a la partida nueva. Si el mapa no existe, responde el error "Mapa invalido". |
| `JOIN_GAME` | `games.find_by_join_code(join_code)` y `is_multiplayer()` | Entra si la partida existe y es multijugador. Si no, responde el error "Codigo de partida invalido". |
| `LOAD_GAME` | `games.find_by_id(target_id)` | Entra a la partida guardada. Si no existe, responde el error "La partida no existe". |
| Otra acción de sesión | — | Responde el error "Accion de sesion desconocida". |

- **Entrar a una partida (`enter`):** crear, unirse y cargar terminan en `game.add_player(player_name, action, responses_queue)`, que devuelve un `JoinResult {accepted, player_id, error}`. Con el mutex de la sesión tomado, `add_player` valida que la partida no esté llena, que el nombre no esté repetido y, al cargar, que el jugador haya participado. Si acepta, asigna el `player_id`, responde OK por la cola y la registra en el `ClientsManager`. Si `accepted` es `false`, el `LobbyHandler` responde el error con el texto de `result.error`.
- **Errores (`respond_error`):** responde un `ServerResponseDTO` con el dominio y la acción del pedido, `STATUS_ERROR` y el mensaje, y `handle` devuelve `std::nullopt`.
- **Copia borrada:** guarda referencias a la cola y al `GamesManager`, y solo tiene sentido como parte de un receiver.
- **Por qué `std::optional`:** "el jugador sigue en el lobby" es un resultado normal, no un error. `optional` lo expresa sin punteros nulos ni parámetros de salida.
- **Por qué una clase aparte:** el receiver queda limitado a leer y despachar, y la lógica del lobby se puede probar sola. Es la separación que muestra el diagrama de la cátedra.

### 3.4.4 `ServerSender`

```cpp
while (should_keep_running()) {
    protocol.send_response(exit_queue.pop());
}
```

- **Es el único hilo que escribe en el socket de su cliente.**
- **Termina cuando:** `kill()` cierra la cola (`ClosedQueue`) o el cliente se va mientras se le escribe (`ConnectionClosed`).
- **Errores inesperados:** el `catch (std::exception&)` los imprime solo si el cierre no fue pedido.

### 3.4.5 `Acceptor`

- **`run()`:** en cada vuelta hace `accept()`, crea un `ClientHandler` con `next_client_id++`, lo arranca, lo guarda en una `std::list<unique_ptr<ClientHandler>>` y llama a `reap_dead()`.
- **`reap_dead()`:** saca de la lista, con `remove_if`, a los que dan `is_dead()`. Al borrarse el `unique_ptr` se ejecuta el destructor del `ClientHandler`, que llama a `kill()` y joinea los hilos.
- **`stop()`:** marca el stop y hace `shutdown` del socket aceptador para que `accept()` lance y el loop termine.
- **Al salir del loop:** `kill_all()` mata y libera todos los `ClientHandler`.

## 3.5 Ciclo de vida de una conexión

```mermaid
stateDiagram-v2
    [*] --> Conectado: accept + new ClientHandler + start()
    Conectado --> EnLobby
    EnLobby --> EnPartida: CREATE / JOIN / LOAD ok
    EnPartida --> EnLobby: EXIT_GAME
    EnLobby --> Terminado: EXIT_CLIENT
    EnLobby --> Terminado: desconexión
    EnPartida --> Terminado: desconexión (leave_game automático)
    Terminado --> Liberado: reap_dead() o kill_all() → kill() + join
    Liberado --> [*]
```

## 3.6 Cierre ordenado

Un hilo bloqueado no vuelve a mirar `should_keep_running()`, así que `stop()` solo no alcanza. Primero hay que **destrabarlo** y después hacer `join()`.

| Bloqueado en | Se destraba con | Qué pasa adentro |
| --- | --- | --- |
| `recv` | `shutdown(SHUT_RDWR)` del socket | `recvall` devuelve menos bytes y se lanza `ConnectionClosed`. |
| `accept` | `shutdown` del socket aceptador | `accept` lanza `LibError`. |
| `pop` | `queue.close()` | `pop` lanza `ClosedQueue`. |

**`shutdown` en lugar de `close`:** `shutdown` corta la comunicación pero el descriptor sigue siendo válido, así que es seguro llamarlo mientras otro hilo está en `recv`. `close` libera el descriptor, y el sistema podría reasignar ese número a otro archivo mientras el hilo todavía lo usa. Por eso el `close` lo hace el destructor de `Socket` (RAII), después del `join`.

**`ClientHandler::kill()`:**

1. `if (killed) return; killed = true;` hace que sea idempotente. Lo pueden llamar `kill_all` y el destructor sin problema.
2. `sender.stop(); receiver.stop();` marca que el cierre es a propósito, así los hilos no imprimen como error las excepciones que van a saltar.
3. `exit_queue.close()` (en un `try`) destraba al sender, que está en `pop`.
4. `protocol.shutdown()` (en un `try`) destraba al receiver, que está en `recv`. Al salir, el receiver llama a `leave_game()`: `remove_player` desregistra la `exit_queue` del `ClientsManager`.
5. `if (started) { sender.join(); receiver.join(); }`: no se puede hacer `join` de un hilo que nunca arrancó.

**Cierre del servidor:**

1. El hilo principal lee `q`.
2. `acceptor.stop()` destraba el `accept`.
3. `acceptor.join()`: antes de terminar, el acceptor hace `kill_all()`.
4. `games_manager.stop_all()` frena y joinea los game loops.

El orden importa. Primero se dejan de aceptar clientes; después se cierran los clientes, que sacan a sus jugadores de las partidas; y al final se cierran las partidas.

**Cierre del cliente:** el dueño de los hilos cierra la cola de salida, lo que destraba al sender. Después llama a `ClientProtocol::shutdown()`, que destraba al receiver, y joinea los dos hilos.

## 3.8 Manejo de errores

| Excepción | La lanza | La atrapan | Significado y acción |
| --- | --- | --- | --- |
| `ConnectionClosed` | `Protocol` | Los 4 senders y receivers | El otro lado cerró: el hilo termina sin imprimir. |
| `ClosedQueue` | `Queue::pop` y `try_pop` | `ClientSender`, `ServerSender`, UI | Cierre pedido: el hilo termina. |
| `LibError` | `Socket` | `Acceptor`, `Protocol::shutdown` | En el acceptor, después de `stop()` es el cierre normal; si no, se imprime. |
| `std::out_of_range` | `actionDispatcher.at()` y `deserializers.at()` | `catch (std::exception&)` del receptor | Byte inválido: esa conexión termina. |
| `std::runtime_error` | Serializadores y deserializadores (sub-acción inválida) | `catch (std::exception&)` del hilo | Se imprime y el hilo termina. |
| `std::invalid_argument` | `ServerSerializer` (dominio no soportado) | `catch (std::exception&)` del `ServerSender` | Se imprime y el sender termina (ver pendientes). |

Todos los `run()` atrapan `std::exception` como red de seguridad: una excepción que escapa de un hilo llama a `std::terminate` y tira todo el proceso. **Para distinguir un cierre pedido de un error real**, los hilos del servidor imprimen el error solo si `should_keep_running()` sigue en `true`, porque si `kill()` llamó antes a `stop()`, la excepción es esperada.

## 3.10 Diagramas de secuencia

**Crear una partida**

```mermaid
sequenceDiagram
    participant UI
    participant CS as ClientSender
    participant CR as ClientReceiver
    participant SR as ServerReceiver
    participant LH as LobbyHandler
    participant GM as GamesManager
    participant GS as GameSession
    participant SS as ServerSender

    UI->>CS: push(OperationDTO CREATE_GAME)
    CS->>SR: [0][0] nombre, jugador, mapa
    SR->>LH: handle(op)
    LH->>GM: is_valid_map + create_game
    GM-->>LH: GameSession&
    LH->>GS: add_player(nombre, CREATE_GAME, exit_queue)
    GS->>SS: push(respuesta OK con player_id)
    GS-->>LH: JoinResult {accepted, player_id}
    LH-->>SR: optional<JoinedGame>
    SS->>CR: [0][0] status, partida, jugador, mapa, msg
    CR->>UI: push(ServerResponseDTO)
```

**Una operación en partida**

```mermaid
sequenceDiagram
    participant UI
    participant CS as ClientSender
    participant SR as ServerReceiver
    participant GS as GameSession
    participant SS as ServerSender (de cada jugador)
    participant CR as ClientReceiver

    UI->>CS: push(OperationDTO UP)
    CS->>SR: [1][0]
    SR->>GS: push_command(PlayerOperation{player_id, op})
    Note over GS: el game loop la procesa en su tick
    GS->>SS: try_push(respuesta) vía ClientsManager
    SS->>CR: [1][0] actor, x, y, energía
    CR->>UI: push(ServerResponseDTO)
```

**Desconexión de un cliente en partida**

```mermaid
sequenceDiagram
    participant C as Cliente
    participant SR as ServerReceiver
    participant GS as GameSession
    participant A as Acceptor
    participant CH as ClientHandler
    participant SS as ServerSender

    C--xSR: se cierra el socket
    SR->>SR: recv → ConnectionClosed
    SR->>GS: leave_game() → remove_player(player_id)
    Note over SR: run() termina, is_dead() = true
    A->>A: próximo accept → reap_dead()
    A->>CH: destructor → kill()
    CH->>SS: exit_queue.close() → ClosedQueue
    CH->>CH: join(sender), join(receiver)
```