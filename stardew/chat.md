# Chat: intercambio de mensajes

El chat usa tres mensajes: una petición del cliente y dos tipos de respuesta del servidor.

- El **remitente** recibe siempre un `CHAT/PLAYER_CHAT`: la confirmación de que su mensaje se entregó, o el error si se rechazó. Con eso imprime su propio mensaje en pantalla.
- Cada **receptor** recibe un `SERVER_IMPULSE/CHAT_UPDATE` con el mensaje que le escribieron.

El remitente **no** recibe un `CHAT_UPDATE` de su propio mensaje, así que nunca lo ve duplicado.

## Mensajes

### Cliente → servidor: `CHAT / PLAYER_CHAT` (enviar un mensaje)

`[4][1]` seguido de:

| Campo | Tipo | Campo del `OperationDTO` | Notas |
| --- | --- | --- | --- |
| modo | `u8` | `sub_action` | `PUBLIC_CHAT`, `PRIVATE_CHAT` o `CHEAT` |
| mensaje | `string` | `message` | |
| destinatario | `string` | `player_name` | **Solo si el modo es `PRIVATE_CHAT`**: nombre del jugador al que se le escribe |

### Servidor → remitente: `CHAT / PLAYER_CHAT` (confirmación o error)

`[4][1]` seguido de:

| Campo | Tipo | Campo del `ServerResponseDTO` | Notas |
| --- | --- | --- | --- |
| estado | `u8` | `status` | `STATUS_OK` si se entregó, `STATUS_ERROR` si se rechazó |
| modo | `u8` | `sub_action` | El modo del mensaje original (`PUBLIC_CHAT` o `PRIVATE_CHAT`) |
| destinatario | `string` | `receiver_name` | Nombre del destinatario si es privado; vacío si es público o si hubo error |
| mensaje | `string` | `message` | Con OK, el mensaje que mandó. Con ERROR, el texto del error |

### Servidor → receptor: `SERVER_IMPULSE / CHAT_UPDATE` (mensaje recibido)

`[6][CHAT_UPDATE]` seguido de:

| Campo | Tipo | Campo del `ServerResponseDTO` | Notas |
| --- | --- | --- | --- |
| modo | `u8` | `sub_action` | `PUBLIC_CHAT` o `PRIVATE_CHAT` |
| remitente | `string` | `sender_name` | Nombre de quien lo escribió |
| mensaje | `string` | `message` | |

## Flujos

### Mensaje público

```mermaid
sequenceDiagram
    participant S as Santi (remitente)
    participant SV as Servidor (ChatRouter)
    participant A as Ana
    participant L as Lolo

    S->>SV: CHAT/PLAYER_CHAT · PUBLIC_CHAT, "buenas"
    SV->>S: CHAT/PLAYER_CHAT · OK, PUBLIC_CHAT, "", "buenas"
    SV->>A: CHAT_UPDATE · PUBLIC_CHAT, "Santi", "buenas"
    SV->>L: CHAT_UPDATE · PUBLIC_CHAT, "Santi", "buenas"
    Note over S: imprime "Vos: buenas"
    Note over A,L: imprimen "Santi: buenas"
```

### Mensaje privado

```mermaid
sequenceDiagram
    participant S as Santi (remitente)
    participant SV as Servidor (ChatRouter)
    participant A as Ana
    participant L as Lolo

    S->>SV: CHAT/PLAYER_CHAT · PRIVATE_CHAT, "hola", "Ana"
    SV->>S: CHAT/PLAYER_CHAT · OK, PRIVATE_CHAT, "Ana", "hola"
    SV->>A: CHAT_UPDATE · PRIVATE_CHAT, "Santi", "hola"
    Note over S: imprime "[privado] Vos → Ana: hola"
    Note over A: imprime "[privado] Santi: hola"
    Note over L: no recibe nada
```

### Mensaje rechazado

```mermaid
sequenceDiagram
    participant S as Santi (remitente)
    participant SV as Servidor (ChatRouter)

    S->>SV: CHAT/PLAYER_CHAT · PRIVATE_CHAT, "hola", "Pepe"
    SV->>S: CHAT/PLAYER_CHAT · ERROR, PRIVATE_CHAT, "", "The player @Pepe is not online"
    Note over S: imprime el error
    Note over SV: nadie más recibe nada
```

## Validaciones del servidor

El `ChatRouter` revisa el mensaje en este orden. Ante el primer problema, le responde al remitente con `STATUS_ERROR` y no le entrega nada a nadie.

| Caso | Modo | Texto del error |
| --- | --- | --- |
| Mensaje vacío | Cualquiera | `The message cannot be empty.` |
| Más de 200 bytes (`ChatRouter::MAX_CHAT_LEN`) | Cualquiera | `The message exceeds the 200-character limit` |
| Privado sin destinatario | Privado | `You must specify a recipient` |
| Privado a uno mismo | Privado | `You can't send a private message to yourself.` |
| Destinatario no conectado a la partida | Privado | `The player @<nombre> is not online` |

## Quién hace qué

| Paso | Clase | Lado |
| --- | --- | --- |
| Serializa la petición | `Chat_CS` | Cliente |
| Deserializa la petición | `Chat_SD` | Servidor |
| Valida y decide a quién le llega cada respuesta | `ChatRouter::route_message` | Servidor |
| Serializa la confirmación o el error | `Chat_SS` | Servidor |
| Serializa el mensaje recibido | `ServerImpulse_SS` | Servidor |
| Deserializa la confirmación o el error | `Chat_CD` | Cliente |
| Deserializa el mensaje recibido | `ServerImpulse_CD` | Cliente |

`ChatRouter::route_message` recibe el id y el nombre del remitente, el `OperationDTO` y un mapa `nombre → player_id` con los jugadores conectados a la partida. Devuelve una lista de `ChatDelivery {receive_id, response}`. Quien lo llama le manda cada `response` a la cola del jugador `receive_id`, con `ClientsManager::send_to`.

## Pendientes

- **Cheats:** el `ChatRouter` no maneja el modo `CHEAT` y devuelve una lista vacía, así que el cheat tiene que procesarlo otra parte del servidor. Si nadie lo hace, el jugador no recibe ninguna respuesta.
- **Límite de largo:** se mide en bytes, así que un mensaje con tildes o eñes llega antes a los 200.
