# Guía de refactor: protocolo e hilos

Revisión del código de red y concurrencia, en servidor y cliente, al 19/11/2026. Para cada punto se indica el problema, dónde está, qué proponer, cuánto cuesta y cómo verificarlo. Está ordenado de lo más urgente a lo más grande.

Las marcas de prioridad:

- **[Bug/Riesgo]**: puede romper algo hoy o es un riesgo real que un corrector puede señalar.
- **[Limpieza]**: cambio chico que mejora claridad, sin cambiar comportamiento.
- **[Diseño]**: refactor más grande; conviene hacerlo de a partes y con tests.

---

## 1. Cómo está armado hoy

### Hilos del servidor

```
main ──────── Server::run: lee stdin hasta "q"
 │
 ├── Acceptor (1 hilo): accept() en loop y crea un ClientHandler por conexión
 │      │
 │      └── por cada cliente, ClientHandler (no es hilo) es dueño de:
 │            ServerProtocol (socket)  +  Queue<ServerResponseDTO> exit_queue
 │            ├── ServerReceiver (hilo): protocol.receive_operation() → ReceiverHandler
 │            │        ├── en el lobby: LobbyHandler → GamesManager (crear/unirse/cargar)
 │            │        └── en partida: GameSession::push_command → Queue<PlayerOperation>
 │            └── ServerSender (hilo): exit_queue.pop() → protocol.send_response()
 │
 └── por cada partida activa, GameSession (no es hilo) es dueño de:
        Queue<PlayerOperation> commands  +  ClientsManager  +  GameLoop (hilo)
        GameLoop: cada tick vacía commands, actualiza GameWorld y responde con
                  ClientsManager::send_to/broadcast, que hace try_push en la exit_queue de cada cliente
```

Total: **1 + 2 por cliente + 1 por partida activa**. Los hilos se comunican solo por colas bloqueantes (`Queue`) y por los monitores `GamesManager`, `GameSession` y `ClientsManager`, que tienen mutex. Eso es lo que pide la cátedra.

### Hilos del cliente

```
Qt (lobby): lobby_backend usa ClientProtocol de forma sincrónica (send + receive en el hilo de Qt)
SDL (juego): Game es dueño de Queue<OperationDTO> outgoing + Queue<ServerResponseDTO> incoming
             ├── ClientSender (hilo): outgoing.pop() → send_operation
             ├── ClientReceiver (hilo): receive_operation_response() → incoming.push
             └── loop de SDL (hilo principal): InputHandler → outgoing; OutputHandler ← incoming (try_pop)
```

### Capas del protocolo

```
Socket ── Protocol (common_src/protocol.*)    primitivas: uint8/16/32, string, long_string; buffer + flush
          DtoCodec (common_src/dto_codec.*)   piezas compartidas: entidades, items, loot, skin, mapas, partidas
          ServerProtocol / ClientProtocol      mapa dominio → (De)Serializer
          *_SS / *_SD / *_CS / *_CD            una clase por dominio y un mapa acción → lambda
```

Formato de cada mensaje: `[dominio u8][acción u8][campos…]`, big endian.

---

## 2. Bugs y riesgos (hacer primero)

### 2.1 [Bug/Riesgo] Un mensaje desconocido desconecta al cliente sin explicar por qué

**Dónde:**
- `client_src/network/client_deserializer.cpp:17` y `server_src/network/server_deserializer.cpp`: `actionDispatcher.at(action_id)`.
- `ServerProtocol::receive_operation` (`server_protocol.cpp:34`) y `ClientProtocol`: `deserializers.at(domain)`.
- `receiver_handler.cpp:68`: `settings_actions.at(operation.action)`.

**Problema:** si llega un dominio o una acción que el otro lado no conoce, `at()` tira `std::out_of_range`. El receiver la atrapa como `std::exception`, escribe "Unexpected error" o similar y **corta la conexión**. Pasa cada vez que alguien agrega un mensaje de un solo lado, por ejemplo un `SERVER_IMPULSE` nuevo sin su deserializador en el cliente. Además, después de un byte desconocido el stream queda desincronizado, así que no se puede "saltear" el mensaje.

**Propuesta:**
1. Una excepción propia en `common_src`, por ejemplo `ProtocolError : std::runtime_error`, con el dominio y la acción en el mensaje.
2. Reemplazar los `.at(...)` por `find` y tirar `ProtocolError("dominio 6, accion 9 desconocida")`.
3. En `ServerReceiver` y `ClientReceiver`, atraparla aparte y loguear claramente. Igual hay que cortar la conexión, porque el stream quedó roto, pero así se sabe por qué.
4. En `ReceiverHandler::handle_game_message` (settings), ignorar la acción desconocida en lugar de tirar.

**Costo:** 1 hora. **Verificación:** un test en `tests/` que mande un dominio inválido y espere `ProtocolError`.

### 2.2 [Bug/Riesgo] `receive_long_string` reserva la memoria que diga el otro lado

**Dónde:** `common_src/protocol.cpp:80`.

**Problema:** lee un `uint32` y hace `std::string str(length, '\0')`. Un mensaje roto o malicioso con `length = 0xFFFFFFFF` intenta reservar 4 GB y el servidor tira `bad_alloc` o se muere. Hoy solo lo usa el mapa (`map_data`), pero es un largo que controla el otro lado.

**Propuesta:** un tope, por ejemplo `constexpr uint32_t MAX_LONG_STRING = 16 * 1024 * 1024;`, y tirar `ProtocolError` si se pasa.

**Costo:** 10 minutos.

### 2.3 [Bug/Riesgo] `send_string` trunca en silencio los textos de más de 65.535 bytes

**Dónde:** `common_src/protocol.cpp:21`. `uint16_t length = str.size();` trunca, pero después manda los bytes **completos**: el largo dice menos de lo que se envía y el otro lado se desincroniza.

**Propuesta:** si `str.size() > UINT16_MAX`, tirar una excepción (o usar `send_long_string`). Hoy ningún mensaje llega a ese tamaño, pero es un error silencioso.

**Costo:** 5 minutos.

### 2.4 [Bug/Riesgo] Las colas de salida del servidor no tienen tope

**Dónde:** `ClientHandler::exit_queue` usa `Queue()`, que en `common_src/queue.h:41` tiene `max_size = UINT_MAX - 1`. `ClientsManager::try_send` (`clients_manager.cpp:13`) usa `try_push`, que con ese tope nunca falla.

**Problema:** si un cliente se cuelga o tiene mala red, el `GameLoop` le sigue encolando snapshots, `ENTITY_UPDATE` y loot 20 veces por segundo y la memoria del servidor crece sin límite. Que el `GameLoop` use `try_push` está bien (nunca se bloquea), pero el tope no existe.

**Propuesta:**
1. Crear la cola con tope, por ejemplo `exit_queue(1000)`.
2. Decidir qué pasa si se llena:
   - **opción simple:** si `try_push` devuelve `false`, el cliente está muy atrasado. Se lo marca para desconectar (por ejemplo cerrando su cola, y el sender termina);
   - **opción fina:** descartar solo los mensajes que se pueden perder (`ENTITY_UPDATE`, `TIME_UPDATE`) y nunca los de respuesta.
3. Loguear cuando pase.

**Costo:** 1 a 2 horas. **Verificación:** un cliente de prueba que se conecta y nunca lee; ver que la memoria del servidor no crece.

### 2.5 [Bug/Riesgo] Un jugador que abre el menú pausa la partida de todos

**Dónde:** `server_src/game/game_loop.cpp:86-94` (`PAUSE_GAME` / `RESUME_GAME` cambian `paused` de todo el `GameLoop`).

**Problema:** en multijugador, cualquiera que abre el menú congela el juego para todos, y si se desconecta sin cerrarlo, queda pausado. El enunciado no pide pausa; el día termina por reloj o cuando todos duermen.

**Propuesta:** pausar solo si la partida no es multijugador. O llevar un conjunto de jugadores que pausaron y pausar si `pausados == conectados`, y sacar al jugador de ese conjunto en `handle_leave`.

**Costo:** 30 minutos.

### 2.6 [Riesgo] Al salir el último jugador, el guardado final bloquea el lobby de todos

**Dónde:** `ReceiverHandler::leave_game` → `GamesManager::release_if_empty` (`receiver_handler.cpp:96`). Toma el mutex de `GamesManager` y destruye la `GameSession`, cuyo destructor hace `loop.join()` y el `GameLoop` guarda la partida al terminar.

**Problema:** mientras se escribe el `.sav` (y el `join` espera el tick en curso), **ningún otro cliente** puede listar, crear ni unirse a partidas, porque todos usan ese mutex. Hoy es rápido, pero el mutex del monitor no debería tomarse mientras se hace I/O ni joins.

**Propuesta:** sacar el `unique_ptr<GameSession>` del mapa con el lock tomado y destruirlo **después** de soltarlo:

```cpp
std::unique_ptr<GameSession> finished;
{
    std::lock_guard<std::mutex> lock(mutex);
    // ... validar, mover a stored_games ...
    finished = std::move(it->second);
    games.erase(it);
}
// finished se destruye aca: join + guardado sin el mutex tomado
```

**Costo:** 30 minutos.

### 2.7 [Riesgo] Los `ClientHandler` muertos se liberan solo cuando se conecta alguien nuevo

**Dónde:** `Acceptor::run` llama a `reap_dead()` solo después de un `accept()` (`acceptor.cpp:21`).

**Problema:** si se desconectan 10 clientes y no entra nadie más, sus `ClientHandler` (con sus hilos ya terminados, pero sin `join`) quedan vivos hasta el próximo `accept` o hasta cerrar el servidor. No es una fuga infinita, pero valgrind y la cátedra lo marcan.

**Propuesta:** está bien como está si se documenta. Si se quiere prolijo, hacer `reap_dead()` también antes de cada `accept()`. El `accept` bloquea, así que no se puede reapear sin conexiones nuevas salvo con un timeout o un hilo aparte, que no vale la pena.

**Costo:** 5 minutos (documentar) o nada.

---

## 3. Limpieza (cambios chicos, mismo comportamiento)

| # | Qué | Dónde | Propuesta |
|---|---|---|---|
| 3.1 | Miembro sin usar | `server_protocol.h:18` `ServerSerializer serializer;` | Borrarlo (y su inicialización en `server_protocol.cpp:9`). |
| 3.2 | Nombre engañoso | `client_serializer.h:37` `send_3_bytes(uint8_t, uint16_t)` | Renombrar a `send_sub_action_and_id`. |
| 3.3 | "PROVISORIO": los cheats son 3 dominios | `protocol_constants.h:19-21` `DECREASE_HP`, `DECREASE_ENERGY`, `INCREASE_GOLD` + 3 clases por lado (`DecreaseLife_SS/SD/CS/CD`…) | Un solo dominio `CHEAT` con acción (`CHEAT_HP`, `CHEAT_ENERGY`, `CHEAT_GOLD`…) y un campo cantidad. Se borran 12 clases y queda listo para los cheats que faltan del enunciado (vida X, energía X, cuidar cultivos, etc.). |
| 3.4 | El servidor "contesta" el volumen | `receiver_handler.cpp` `SOUND_CONTROL`/`MUSIC_CONTROL` | El volumen es solo del cliente: no hace falta viajar al servidor. Se puede manejar en SDL y sacar estos mensajes. |
| 3.5 | Archivo en el lugar equivocado | `common_src/player_operation.h` | Solo lo usa el servidor: moverlo a `server_src/game_session/`. |
| 3.6 | Typo | `responses_msg.h` `UNKOWN_SESSION_ACT` | `UNKNOWN_SESSION_ACTION`. |
| 3.7 | Nombres de colas confusos | `exit_queue` (servidor, "cola de salida"), `outgoing`/`incoming` (cliente) | Unificar: `outbox` / `inbox`, o `to_client` / `from_client`. |
| 3.8 | Mensajes de error en inglés | `client_receiver.cpp`, `client_sender.cpp` ("Unexpected error") y `thread.h` | Uniformar idioma y decir qué hilo falló. |

---

## 4. Refactors de diseño (más grandes)

### 4.1 [Diseño] Cada mensaje está escrito en cuatro lugares

**Problema:** el formato de un mensaje cliente→servidor se escribe dos veces: en `*_CS` (cliente manda) y en `*_SD` (servidor lee). El de un mensaje servidor→cliente, en `*_SS` y `*_CD`. Son cuatro clases base casi iguales, cada una con `actionDispatcher` y `dispatch_sub_action`, y unas 40 subclases registradas a mano en `ServerProtocol` y `ClientProtocol`. Agregar un mensaje (como pasó con regalos, piedras o calidad) obliga a tocar 4 archivos en espejo, y si uno queda distinto, el stream se desincroniza (ver 2.1). Los tests de `tests/` lo detectan, pero solo si alguien escribe el test.

**Propuesta, de a pasos:**

1. **Unificar las bases** (bajo riesgo): una sola plantilla en `common_src/`:

   ```cpp
   template <typename In, typename Out>
   class Dispatcher {
   protected:
       Protocol& protocol;
       DtoCodec codec;
       std::unordered_map<uint8_t, std::function<Out(In)>> actions;
       // dispatch_sub_action una sola vez
   };
   ```

   Los cuatro lados heredan de ella. Se borra el código duplicado de `dispatch_sub_action` y los constructores.

2. **Codec por mensaje** (más trabajo, mucho más seguro): en `common_src/messages/`, un par `write`/`read` por mensaje, usado por los dos lados:

   ```cpp
   // common_src/messages/gift_messages.h
   void write_gift_offered(Protocol& p, DtoCodec& c, const ServerResponseDTO& dto);
   ServerResponseDTO read_gift_offered(Protocol& p, DtoCodec& c);
   ```

   `ServerImpulse_SS` registra `write_gift_offered` y `ServerImpulse_CD` registra `read_gift_offered`. El formato queda definido **una sola vez**, y un test genérico de ida y vuelta (`write` → `read` → comparar) cubre cada mensaje.

3. **Registro en una tabla**: `ServerProtocol` y `ClientProtocol` arman sus mapas desde una sola lista de dominios en lugar de 10 `make_unique` a mano por mapa.

**Costo:** el paso 1 lleva medio día; el 2, uno o dos días, migrando un dominio por vez con sus tests. **Riesgo:** medio; los tests de protocolo existentes (`tests/*_test.cpp`) son la red de seguridad, así que hay que correrlos después de cada dominio migrado.

### 4.2 [Diseño] `ServerResponseDTO` es un struct con ~30 campos para todos los mensajes

**Problema:** cada mensaje usa 3 o 4 campos, y no queda claro cuáles. Hay campos que significan cosas distintas según el mensaje: `target_id` es el slot, el id de cofre, el de loot o el del otro jugador; `actor_id` es el jugador o quien regala; `items` es el inventario o el item ofrecido. Se pueden olvidar campos (el compilador no avisa) y los serializadores copian campos que no corresponden.

**Propuesta (incremental, sin romper todo):**
- **Mínimo:** funciones constructoras por mensaje, en un solo lugar del servidor (`server_src/network/responses.h`), por ejemplo `make_gift_offered(giver_id, name, item, message)`. Así quien arma el mensaje no tiene que saber qué campos usa.
- **Completo:** un struct por mensaje (`GiftOffered`, `RockEntity`, …) y `using ServerMessage = std::variant<…>`. El serializador hace `std::visit`. Es lo más prolijo, pero toca todo el código que arma respuestas; solo si sobra tiempo.

**Costo:** el mínimo lleva medio día; el completo, varios días.

### 4.3 [Diseño] `DtoCodec::send_entities` crece con un `if` por tipo de entidad

**Dónde:** `common_src/dto_codec.cpp:33` (y su `receive_entities`): `if BED → width/height`, `if MONSTER|SOIL|ANIMAL|ROCK → kind`, `if SOIL → watered`, `if PLAYER → max_hp/max_energy`, `if ROCK → max_hp`… El emisor y el receptor tienen que tener **exactamente** las mismas condiciones en el mismo orden.

**Propuesta:** una tabla de "qué campos opcionales lleva cada tipo", usada por los dos métodos:

```cpp
struct EntityFields {
    bool size, kind, watered, max_stats, max_hp;
};
const EntityFields& fields_for(uint8_t type);  // una entrada por ENTITY_TYPE_*
```

Así agregar un tipo es agregar una línea y no dos bloques de `if` que tienen que coincidir.

**Costo:** 1 a 2 horas, con los tests de entidades que ya existen (`crop_test`, `mineral_test`).

### 4.4 [Diseño] El lobby usa el socket de forma sincrónica en el hilo de Qt

**Dónde:** `client_src/lobby/lobby_backend.cpp` (`send_request`: manda y espera la respuesta en el mismo hilo).

**Problema:** si el servidor tarda (por ejemplo, cargando una partida grande o por el punto 2.6), la ventana de Qt se congela. No es un error de concurrencia, porque en el lobby hay un solo hilo usando el socket, pero se nota en la experiencia de usuario.

**Propuesta:** está bien para la entrega si no se nota. Si se quiere arreglar, el pedido se puede hacer con `QtConcurrent::run` y volver con una señal. No conviene usar los hilos `ClientSender`/`ClientReceiver` en el lobby, porque complica el traspaso del protocolo al juego.

---

## 5. Lo que ya está bien (no tocar)

Sirve para la defensa del TP:

- **Monitores:** los hilos solo se comunican por colas bloqueantes y monitores. `GameLoop` nunca toca un socket y nunca se bloquea: usa `try_pop` y `try_push`.
- **Cierre ordenado del servidor:** `q` → `Acceptor::stop` (shutdown del socket aceptador) → `kill_all` (cierra colas y hace shutdown de cada socket, lo que destraba los `recv`) → `join` de todo → `GamesManager::stop_all` (cada `GameSession` hace `stop` + `close` + `join` de su loop y guarda). Con eso los clientes se cierran solos, como pide el enunciado.
- **Cierre del cliente:** `Game::close_everything` cierra la cola de salida, hace `join` del sender, `shutdown` del socket y `join` del receiver, en ese orden, que es el correcto.
- **Mensajes atómicos:** `Protocol` arma cada mensaje en un buffer y lo manda con un solo `sendall` (`flush`). Si la serialización falla a mitad, `discard_pending` evita mandar un mensaje cortado.
- **Pertenencia clara:** `ClientHandler` es dueño del protocolo, la cola y los dos hilos. `ClientsManager` guarda punteros a esas colas y se limpian en `remove_player` antes de destruirlas: el receiver llama a `disconnect()` al terminar.
- **`GamesManager` evita una carrera:** crea o activa la partida y mete al jugador en una sola sección crítica (`*_and_enter`), así que `release_if_empty` no puede destruirla en el medio.
- **El game loop compensa atrasos:** si un tick tarda más que el período, `ticks_to_advance` recupera el tiempo sin acumular.

---

## 6. Orden sugerido

| Orden | Puntos | Por qué |
|---|---|---|
| 1 | 2.1, 2.2, 2.3, 3.1 | Una tarde. Elimina los cortes de conexión misteriosos y los riesgos de memoria. |
| 2 | 2.5, 2.6 | Bugs de multijugador que se ven al probar con dos clientes. |
| 3 | 3.3 (dominio `CHEAT`) | Hay que hacer los cheats del enunciado de todas formas: conviene ordenarlo antes de agregar 6 cheats nuevos. |
| 4 | 2.4 | Tope de colas: importante para la robustez, pero hay que decidir la política. |
| 5 | 4.3, 4.1 paso 1 | Bajan la duplicación sin tocar el formato en el cable. |
| 6 | 4.1 paso 2, 4.2 | Solo si sobra tiempo; son los más grandes. |
| — | 3.x restantes | Cuando se toque ese archivo por otro motivo. |

**Después de cada paso:** correr `./taller_tests` (los tests de protocolo usan sockets reales) y probar una partida con dos clientes: entrar, moverse, chatear, salir uno y que el otro siga. Y por último cerrar el servidor con `q` con clientes conectados.

Para el informe técnico, la sección 1 (diagramas de hilos y capas) y la 5 (por qué es correcto) se pueden reusar casi tal cual.
