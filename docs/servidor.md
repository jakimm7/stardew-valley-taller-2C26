# Servidor

## Visión general

El servidor maneja concurrencia con múltiples usuarios y varias partidas a la vez.
Cada partida tiene su propio hilo de game loop, que simula el mundo a una cantidad
fija de ticks por segundo establecida en `server.toml`.
Los clientes no tocan el estado del juego: mandan comandos por una cola y reciben
respuestas por otra. Toda la lógica, incluidos los cheats, corre en el servidor.

Este documento cubre todo `server_src/` menos `network/` (sockets, protocolo, sender y receiver), que solo aparece cuando hace falta para explicar un flujo. Las rutas son relativas a `stardew/server_src/`. Los hilos, las colas y el protocolo están en [`protocolo_e_hilos.md`](protocolo_e_hilos.md).

| Carpeta         | Qué tiene                                                                    |
| --------------- | ---------------------------------------------------------------------------- |
| `config/`       | `ConfigLoader` y un struct por sección del TOML                              |
| `game_session/` | Partidas, jugadores conectados y lobby                                       |
| `game/`         | Game loop, mundo, zonas (granja, mina, centro comunitario), chat, regalos y guardado |
| `game/model/`   | Reglas del juego: ítems, cultivos, animales, enemigos, minerales, trampas, comerciantes y centro comunitario |
| `network/`      | Aceptador, handlers por conexión y protocolo (ver [`protocolo_e_hilos.md`](protocolo_e_hilos.md)) |

## Punto de entrada

El servidor se lanza con `taller_server <puerto>` y se cierra escribiendo `q` en la entrada estándar. `main.cpp` valida los argumentos y hace dos cosas antes de construir el `Server`:

- `DataDir::enter()` cambia el directorio de trabajo a la carpeta de datos (`TALLER_DATA_DIR`, que define CMake). Una vez instalado es `~/.local/share/stardew_valley`; en desarrollo es la carpeta `stardew/`. Desde ahí se leen `maps/` y se escriben `saves/`.
- `config_path()` usa `~/.config/stardew_valley/server.toml` si existe y, si no, `config/server.toml`.

Cualquier excepción que escape se imprime y el proceso sale con código de error.

`Server` es dueño de tres objetos. El orden en que se declaran importa, porque cada uno usa al anterior:

1. `GameConfig config`: se carga en el constructor con `ConfigLoader(config_path).load()`. Si el TOML es inválido, el servidor no arranca.
2. `GamesManager games_manager`: guarda una referencia a `config`, carga los mapas e indexa las partidas guardadas.
3. `Acceptor acceptor`: abre el socket en el puerto y recibe una referencia a `games_manager`.

`Server::run()` hace todo el ciclo de vida:

1. `acceptor.start()`: lanza el hilo aceptador.
2. Lee líneas de `stdin` hasta recibir `q` o EOF. El hilo principal queda bloqueado acá.
3. `acceptor.stop()` y `acceptor.join()`: deja de aceptar y cierra los `ClientHandler`.
4. `games_manager.stop_all()`: destruye todas las `GameSession`. Cada destructor frena y joinea su `GameLoop`, que guarda la partida antes de terminar.

## Configuración

`ConfigLoader` lee el TOML con toml++ una sola vez, al arrancar. Devuelve un `GameConfig` que se comparte por referencia constante con `GamesManager`, cada `GameSession`, `GameLoop` y `GameWorld`.

Cada sección del TOML tiene su propio struct en `config/` y su propio método `load_*`. **Todas las claves son obligatorias**: no hay valores por defecto en el código. El helper `require<T>` lanza `std::runtime_error` si una clave falta o tiene un tipo incorrecto, y cada `load_*` valida los rangos. Así ninguna regla del juego queda escrita como número fijo en el código.

| Sección TOML | Struct | Qué configura | Validaciones principales |
| --- | --- | --- | --- |
| `[server]` | `ServerConfig` | `ticks_per_second`, `max_players` | ambos > 0 |
| `[player]` | `PlayerConfig` | Vida, energía y oro iniciales, spawn, paso, espada, costos de energía de cada acción, rango para levantar loot, umbrales de agotado y malherido | vida y energía > 0, `min_initial_gold` ≤ `max_initial_gold`, porcentajes ≤ 100 |
| `[day]` | `DayConfig` | `speed` (`slow` / `medium` / `fast`) elige entre `slow_minutes`, `medium_minutes` y `fast_minutes`: minutos reales que dura un día | `speed` válida, duración > 0 |
| `[house]` | `HouseConfig` | Tamaño y posición de las camas, tamaño de cada mueble | camas y muebles de al menos 1x1, muebles conocidos |
| `[npcs]` | `NpcsConfig` | Posición de Marnie, Clint, Pierre y Robin, y rango para hablarles | - |
| `[prices]` | `PricesConfig` | Precio de venta de minerales, cultivos, productos animales y animales; multiplicador por calidad | 5 multiplicadores positivos |
| `[shop]` | `ShopConfig` | Qué vende y qué compra cada comerciante y cuántas ofertas sortea por día | items conocidos, precio presente |
| `[enemies]` | `EnemiesConfig` | Vida, daño y movimiento de cada enemigo, manadas de orcos, vampiros, calavera, retroceso, drops de oro y cantidad por nivel de mina | probabilidades en [0, 1], vida entre 1 y 255, mínimos ≤ máximos |
| `[crops]` | `CropsConfig` | Días de crecimiento y riegos por día de cada cultivo, días secos hasta resecarse | días > 0, riegos entre 1 y 10 |
| `[crop_quality]` | `CropQualityConfig` | Peso del riego, días de gracia para cosechar, suerte y umbrales de cada calidad | umbrales en orden creciente |
| `[chests]` | `ChestsConfig` | Cofres de oro por día en la mina y oro que dan | `min_gold` ≤ `max_gold` |
| `[storage_chests]` | `StorageChestsConfig` | Slots de los cofres de la granja y rango para abrirlos | slots > 0 |
| `[animals]` | `AnimalsConfig` | Máximo de vacas y gallinas, días por producto, ordeñe y movimiento | días > 0 |
| `[gifts]` | `GiftsConfig` | Rango para regalar y segundos que dura una oferta | ambos > 0 |
| `[minerals]` | `MineralsConfig` | Rocas por nivel, energía por golpe, peso y golpes de cada mineral | golpes > 0 |
| `[community_center]` | `CommunityCenterConfig` | Qué pide cada set del centro comunitario y su premio | cantidades > 0 |
| `[traps]` | `TrapsConfig` | Daño y ciclo de los pinches y el lanzallamas | `active_ticks` entre 1 y `period_ticks` |

Al final, `load()` valida reglas que cruzan secciones: los orcos que pide el centro comunitario no pueden superar el tamaño máximo de una manada, y tiene que haber al menos una cama por jugador posible (`house.beds` ≥ `max_players`).

## GameSession

Esta capa decide a qué partida entra cada cliente. Una vez que el cliente entró, sus comandos van directo a la cola de esa partida.

### LobbyHandler

Cada conexión tiene su `LobbyHandler`, que solo interpreta los mensajes de `SESSION_ADMIN` mientras el cliente está en el lobby. Lo usa únicamente el hilo receiver de esa conexión, así que no necesita mutex. Arma una tabla de acción a método (`std::unordered_map<uint8_t, Action>`) en lugar de un `switch`:

- Listar mapas y listar las partidas del jugador.
- Crear, unirse con código o cargar una partida.

Si el jugador entró, devuelve la `GameSession` y su `player_id`; si no, responde el error al cliente y sigue en el lobby.

### GamesManager

`GamesManager` es un monitor: todos sus métodos públicos toman el mismo `std::mutex`. Lo crea `Server` y lo comparten todos los receivers.

**Mapas.** Al arrancar lee los `.toml` de `maps/`, los valida con `MapValidator` y descarta los que tienen errores, imprimiendo el motivo. Si no queda ninguno válido, el servidor no arranca. Cada vez que un cliente pide la lista se vuelven a leer, así que se pueden agregar mapas del editor sin reiniciar el servidor. Cada mapa válido se guarda como `ServerMap`: nombre de archivo, el TOML original (que se le manda al cliente), el `WorldMap` y su `ZoneLayout`.

**Partidas.** Guarda dos mapas indexados por `game_id`:

- `games`: partidas activas, cada una con su hilo (`std::unique_ptr<GameSession>`).
- `stored_games`: partidas guardadas en disco y sin hilo. Al arrancar se indexan los `.sav` de `saves/` leyendo solo el encabezado y los jugadores.

Cada partida tiene un **código de invitación** de 6 caracteres que no se repite entre partidas activas, guardadas ni en cierre. El alfabeto no tiene caracteres parecidos (`0`/`O`, `1`/`I`). El código también es el nombre del archivo de guardado.

**Entrar.** `create_and_enter`, `join_and_enter` y `load_and_enter` buscan o crean la partida y meten al jugador sin soltar el mutex, para que `release_if_empty` no la pueda destruir en el medio. Si la partida estaba guardada, se activa (se crea su `GameSession`) solo si el jugador puede entrar: para cargarla tiene que haber jugado en ella y para unirse no tiene que haber jugado antes con ese nombre. Solo se puede usar un código de una partida en la que se activó el multijugador.

**Salir.** Cuando el último jugador se desconecta, `release_if_empty` saca la partida de `games` y la destruye fuera del mutex: el destructor joinea el loop, que hace el guardado final. Mientras tanto su código queda reservado en `closing`. Después la partida pasa a `stored_games`, para que se pueda volver a cargar.

### GameSession

Una `GameSession` es una partida. Es dueña de su cola de comandos (`Queue<PlayerOperation> incoming`), de su `ClientsManager`, de su `GameSaver` y de su `GameLoop`. En el constructor, si existe un guardado con su código, lo carga en el loop; después arranca el hilo. El destructor lo frena: `loop.stop()`, después `incoming.close()` y después `loop.join()`.

Lleva la lista de miembros (`members`): todos los que jugaron alguna vez en la partida, con su skin y, si están conectados, su `player_id`. Con eso controla:

- Que no se pase de `max_players` conectados.
- Que no haya dos conexiones con el mismo nombre.
- Que al cargar se use la skin guardada y no la que manda el cliente.

`add_player` primero le manda al cliente la respuesta de que entró, con el mapa. Si su cola de salida está llena, no lo agrega. Después registra su cola en el `ClientsManager` y encola un `SESSION_ADMIN` para que el loop lo agregue al mundo. `remove_player` hace lo inverso y encola un `SETTINGS/EXIT_GAME`. Así el `GameWorld` solo lo modifica el hilo del loop.

`enable_multiplayer` marca la partida como multijugador y avisa al loop, que la guarda con ese dato.

### ClientsManager

`ClientsManager` es el monitor que usa el `GameLoop` para mandar respuestas. Guarda un mapa de `player_id` a puntero a la cola de salida de ese cliente, protegido por un mutex.

- `send_to(id, dto)`: manda a un solo jugador.
- `broadcast(dto)`: manda a todos los jugadores de la partida.
- `broadcast_except(id, dto)`: manda a todos menos a uno (por ejemplo, el aviso de que alguien entró).

Todos usan `try_push`. Si la cola de un cliente está llena, ese cliente no está leyendo sus mensajes: se le cierra la cola, lo que termina su conexión. Si la cola ya estaba cerrada, se ignora. Así, un cliente lento o desconectado no puede trabar ni tirar abajo el loop.

## Game loop y mundo

Cada partida corre su propio `GameLoop` (un `Thread`), que es el único hilo que toca su `GameWorld`. Por eso el mundo no tiene mutex.

### Manejo de ticks

Con la config por defecto, el período es `1 / ticks_per_second`, o sea 1/30 s (unos 33 ms). En cada vuelta procesa los comandos pendientes sin bloquearse (`try_pop`) y ejecuta cada uno. Después, si la partida no está en pausa, avanza el mundo con los ticks que hayan pasado.

Si una vuelta tardó más que el período, el loop no intenta recuperar durmiendo menos. Calcula cuántos ticks enteros se perdieron y los suma a `ticks_to_advance`. Así el reloj del juego sigue al tiempo real aunque algunas vueltas sean lentas. El loop termina con `stop()`, o cuando la cola está cerrada y se lanza `ClosedQueue`. Al salir guarda la partida.

La pausa solo se permite si hay un único jugador conectado. Se levanta sola cuando alguien entra o sale.

### Qué hace cada comando

`handle_operation` despacha según el dominio del mensaje:

| Dominio | Qué hace |
| --- | --- |
| `SESSION_ADMIN` | Agrega al jugador al mundo, guarda y le manda la hora y el estado de su zona |
| `SETTINGS` | Multijugador, pausa, reanudar y salida del jugador |
| `MOVEMENT` | Cambia la dirección en la que se mueve el jugador; el paso se da en cada tick |
| `MAP` | Abre o cierra el mapa del mundo: mientras está abierto, recibe la ubicación de los jugadores cada 6 ticks |
| `INTERACT` | Cama, comerciantes, regalos, muebles, cofres, warps, centro comunitario, loot e inventario |
| `CHAT` | Chat entre jugadores (`ChatRouter`) o comandos a un comerciante |
| `CHEAT` | Aplica el cheat en el servidor y manda el estado actualizado |

Si llega un comando de un jugador que no está en el mundo, se descarta, salvo los de `SESSION_ADMIN` y `SETTINGS`. Un jugador desmayado solo puede usar el chat y los cheats.

El loop responde por zona: usa `players_in_zone` para elegir a quién mandarle y `ClientsManager::send_to` para cada envío. Cuando un jugador cambia de zona, se manda el estado completo (snapshot) de la zona de la que salió y de la que entró, seguido del loot del piso. Lo que es igual para todos va con `broadcast`: la hora (cada 10 minutos de juego y al empezar un día), los avisos de descanso y los del día nuevo.

### En cada tick

`update_game_state` hace, en orden:

1. Mueve a los jugadores que están caminando.
2. `world.update(ticks)`: avanza la mina, los animales, los regalos pendientes y el reloj.
3. Manda vida y energía a los jugadores que recibieron daño, o el aviso si se desmayaron.
4. Levanta el loot que quedó al alcance de cada jugador.
5. Manda los enemigos de cada nivel de la mina, los animales de la granja y los cambios de trampas.
6. Manda los avisos pendientes: regalos, combate, cultivos con sed e indicaciones de interacción.
7. Si corresponde, manda la hora, la ubicación de los jugadores y el día nuevo.

Los cambios que detecta el mundo quedan como flags o listas pendientes (por ejemplo, `take_combat_notices` o `take_farm_refresh`). El loop los consume una sola vez y decide a quién mandárselos. Así el mundo no sabe nada de colas ni de red.

### GameWorld

`GameWorld` es la fachada del estado de una partida. Guarda los jugadores conectados en un map cuya clave es el id del jugador, los desconectados (`offline_players`) por nombre para restaurarlos si vuelven, y una referencia a la config. Delega cada parte del juego en una clase propia:

| Clase | Qué maneja |
| --- | --- |
| `GameClock` | Hora y día |
| `House` | Casa y camas |
| `Decorations` | Muebles colocados en la casa y la granja |
| `Farm` | Tierra arada, cultivos, riego y cofres de la granja |
| `AnimalFarm` | Vacas y gallinas |
| `Mine` | Niveles de la mina: enemigos, rocas, trampas, llamas y cofres de oro |
| `CommunityCenter` | Sets del centro comunitario y sus premios |
| `NPC` (uno por comerciante) y `MarketModifiers` | Ofertas del día y descuentos del mercado |
| `GiftExchange` | Regalos entre jugadores |

Los ítems tirados en el piso (`loot`) son de todas las zonas y los maneja el propio `GameWorld`.

`ZoneLayout` traduce los ids de zona del mapa a índices: granja (la zona de inicio del mapa), casa (`home`), mercado (`market`), centro comunitario (`community_center`) y los niveles de la mina, ordenados por profundidad. Si al mapa le falta alguna zona, no se puede cargar.

### Día y noche

`GameClock` cuenta ticks. Un día de juego son 1200 minutos (de 6 a 2) y dura en tiempo real los minutos que define `[day]`.

Un día nuevo empieza cuando se termina el día (a las 2) o cuando todos los jugadores están durmiendo o desmayados (`all_players_ready`). Al empezar:

- Los que durmieron recuperan toda la vida y energía; los demás, la mitad. Los que no estaban en la cama a las 2 se desmayan y se avisa por el chat.
- Todos despiertan en su cama.
- Los comerciantes sortean las ofertas del día y se reponen los cofres de oro de la mina.
- Crecen los cultivos y se resecan los que no se regaron. Las gallinas dejan huevos y las vacas quedan listas para ordeñar.
- Se guarda la partida y se manda el estado de todas las zonas.

Durante el día, los cultivos vuelven a pedir agua en cada ventana de riego. Se avisa por el chat y se reenvía la granja.

### Player

`Player` guarda id, nombre, skin, zona, posición, dirección, vida, energía, oro, sus máximos e inventario. Se encarga de realizar su propio movimiento (más lento si está agotado), gastar y recuperar energía y vida, manejar su inventario y construir sus DTOs. Hay dos constructores: uno para un jugador nuevo, que recibe el kit inicial y oro al azar entre `min_initial_gold` y `max_initial_gold`, y otro para un jugador que vuelve desde el guardado.

### Chat y regalos

`ChatRouter` decide a quién le llega cada mensaje. El cliente indica si es público o privado (cuando el jugador escribe `@nombre`) y, si es privado, el destinatario. Un mensaje público va a todos los conectados y uno privado solo al destinatario. El remitente recibe la confirmación o el error: mensaje vacío o de más de 200 caracteres, destinatario que no está conectado o mensaje privado a sí mismo.

`GiftExchange` maneja los regalos entre jugadores. Quien regala ofrece el stack de un slot a un jugador cercano; el ítem no se mueve hasta que el otro acepta, y se vuelve a verificar al aceptar. Cada jugador puede tener a lo sumo un regalo pendiente para dar y uno para recibir. Si nadie responde en `gifts.offer_seconds`, el regalo vence; si uno de los dos se va de la partida, se cancela. En los dos casos se les avisa a ambos.

## Lógica del juego

Las reglas están en `game/model/` y en las clases de zona de `game/` (`Farm`, `Mine`, `CommunityCenter`). Todos los números (precios, daños, probabilidades, tiempos) salen del TOML. Donde hay variantes de un mismo concepto se usa herencia y polimorfismo: cada subclase redefine solo lo que la distingue, sin preguntar por el tipo.

### Ítems e inventario

Un `Item` es un tipo, una calidad y una cantidad. `item.cpp` define, para cada tipo, su categoría (herramienta, semilla o ninguna), su nombre en los comandos y en el TOML (por ejemplo `semilla_papa`) y su precio de venta. El precio sale de `[prices]` multiplicado por el factor de su calidad: base, buena, excelente, increíble o perfecta.

`Inventory` es un vector de slots opcionales. Los ítems del mismo tipo y calidad se apilan hasta 50 por slot. El jugador tiene 9 slots y empieza con pico, regadera, pala y espada. Los cofres de la granja (`StorageChest`) usan la misma clase con `storage_chests.slots` slots, y `move_items` pasa ítems entre los dos apilando donde puede.

**Usar el ítem seleccionado** (`GameWorld::use_item`) sigue este orden:

1. Si hay una vaca lista adelante, la ordeña.
2. Si hay un cultivo maduro adelante, lo cosecha, con cualquier ítem en la mano.
3. Si el ítem es un mueble o un cofre, lo coloca en la baldosa de adelante.
4. Si es una herramienta, la usa: la espada ataca, el pico pica, la pala ara y la regadera riega.
5. Si es una semilla, la planta.

**Loot.** Lo que queda en el piso (drops de enemigos y minerales, huevos, premios que no entraron en el inventario) es un `LootDrop` de una zona. Se levanta solo cuando el jugador pasa a `player.loot_pickup_range` o menos, o con `E`. La excepción son los cofres de oro del primer nivel de la mina: hay que abrirlos a mano y dan entre `chests.min_gold` y `chests.max_gold` de oro. Cada día se reponen `chests.per_day` cofres.

### Cultivos

`FarmLand` guarda las baldosas aradas de la granja y el `Crop` plantado en cada una. Hay cuatro cultivos (frutilla, cebolla de verdeo, papa y calabaza), cada uno con sus días hasta madurar y sus riegos por día (`[crops]`).

**Riego por ventanas.** El día se divide en tantas ventanas iguales como riegos pide el cultivo, y en cada ventana vuelve a pedir agua. Al empezar un día, el cultivo crece si recibió los riegos del día anterior. La papa puede saltearse algunos (`*_skippable_waterings`). Si no los recibió, no crece y suma un día seco; después de `dry_days_to_wither` días secos seguidos se reseca y solo se puede sacar.

**Calidad.** Al cosechar, `Crop::harvest_quality` combina dos puntajes de 0 a 1:

- Riego: cuánto se tardó en regar desde que empezó cada ventana, en promedio.
- Cosecha: cuánto se tardó en cosechar desde que maduró. Llega a 0 a los `harvest_grace_days` días.

Los pondera con `water_weight`, multiplica por un factor de suerte entre `luck_min` y `luck_max`, y compara con los umbrales de `[crop_quality]` para elegir la calidad.

### Animales

`AnimalFarm` tiene las vacas y gallinas de la granja, compartidas por todos los jugadores. `Animal` es la clase base: deambula alrededor de donde apareció y cada `days_per_product` días tiene su producto listo. Cada subclase define cuál es su producto y si necesita que la atiendan:

- `Cow`: da leche y espera a que la ordeñen (`milk_range`, `milking_energy_cost`). Una vaca sin ordeñar no acumula.
- `Chicken`: pone el huevo sola al empezar el día, y queda como loot al lado.

Se compran y venden a Marnie, hasta `cow_max` y `chicken_max`.

### Comerciantes y mercado

`NPC` es la base de los cuatro comerciantes (`Pierre`, `Marnie`, `Clint` y `Robin`). Cada uno tiene su saludo, su lista de comandos y su tienda de `[shop]`: qué vende (con precio), qué compra y cuántas ofertas sortea por día (`restock`). Los comandos son `consultar_catalogo`, `comprar <ítem> <cantidad>` y `vender <ítem> <cantidad>`. Marnie además vende y compra animales, redefiniendo `buy_other` y `sell_other`.

`MarketModifiers` aplica el premio del set de dinero del centro comunitario. Se activa al día siguiente de completarlo y dura ese día: descuento de `market_discount_percent` al comprar y venta multiplicada por `sell_multiplier`.

### Mina

Cada nivel de la mina es una zona del mapa. `Mine` puebla un nivel cuando entra el primer jugador y lo vacía cuando sale el último, así que al volver está distinto.

**Al poblar un nivel:**

- `LevelSpawner` pone esqueletos, parejas de vampiros y manadas de orcos. La cantidad es `base + per_level × profundidad`, en baldosas libres lejos de las entradas (`spawn.safe_radius`). Con probabilidad `skull.spawn_chance`, pone además una calavera.
- `RockSpawner` pone `rocks_per_level` rocas. El mineral se elige al azar según su peso (`weight`) y el oro solo aparece desde `gold_min_level`.
- `TrapSpawner` crea las trampas que el editor de mapas dejó en el nivel.

**Minerales.** `Mineral` es la base. Una roca se rompe después de `hits` golpes con el pico, y cada golpe cuesta `energy_per_hit`. Al romperse suelta su mineral, salvo dos casos especiales redefinidos en las subclases:

- El lapislázuli (`Lapislazuli`) puede romperse sin dejar nada (`break_chance`).
- La plata (`Silver`) puede llamar a una manada de orcos (`orc_pack_chance`).

**Enemigos.** `Enemy` es la base: deambula cerca de donde apareció y, si un jugador está a `chase_radius` o menos, lo persigue y le pega cuerpo a cuerpo con un tiempo de espera entre golpes. Un espadazo le saca `sword_damage` (la mitad si el jugador está malherido), lo empuja `knockback_px` y lo deja aturdido unos ticks. Al morir puede dar oro al jugador (`gold_drop_chance`). Lo que cambia cada subclase:

| Subclase | Qué redefine |
| --- | --- |
| `Skeleton` | Nada: usa el comportamiento base |
| `Orc` | Aparece en manadas que comparten `group_id` y puede soltar plata (`roll_drop`) |
| `Vampire` | Va en pareja. Cuando muere uno, el otro entra en frenesí. Puede revivir (`can_revive`): si hay un jugador malherido o desmayado cerca, vuelve después de `vampire_revive_ticks` |
| `VampireFemale` | Es más rápida (`speed_factor`), y más todavía en frenesí |
| `VampireMale` | Pega más fuerte en frenesí (`melee_damage`) |
| `Skull` | No se puede matar ni empujar y no pega cuerpo a cuerpo: dispara llamas (`Flame`) a los jugadores en `shoot_range` |

**Trampas.** `Trap` es la base: tiene un ciclo de `period_ticks`, está activa los primeros `active_ticks` y lastima a cada jugador una sola vez por ciclo. Cada subclase define qué baldosas cubre (`covers`): `SpikeTrap` solo la suya y `FlamethrowerTrap` una línea de `range_tiles` baldosas hacia donde mira.

### Centro comunitario

`CommunityCenter` tiene cinco sets (`Bundle`). Cada uno redefine qué acepta y qué premio da (`give_reward`). Los premios van a todos los jugadores conectados, a través de `RewardContext`; si alguno tiene el inventario lleno, el premio queda en el piso.

| Set | Qué pide | Premio |
| --- | --- | --- |
| `MetalBundle` | Carbón, lapislázuli, plata y oro | Oro |
| `CropBundle` | Los cuatro cultivos | Semillas de cada cultivo |
| `AnimalProductBundle` | Leche y huevos | Vacas y gallinas |
| `MoneyBundle` | Una cantidad de oro | Descuento y mejor venta en el mercado por un día |
| `CombatBundle` | Cuatro desafíos de combate | Más vida y energía máximas (`stats_bonus_percent`) |

El set de combate hay que empezarlo y, cuando se cumplen los desafíos, reclamarlo. Cada desafío es una subclase de `CombatCondition`:

- `ConsecutiveRoomsKills`: matar esqueletos en niveles seguidos.
- `SameGroupKills`: matar a los dos vampiros de una pareja, y matar orcos de una misma manada.
- `SurviveRoom`: pasar `skull_room_ticks` en el nivel de una calavera sin recibir daño.

El progreso de cada set se guarda con la partida. Cuando se completan todos, se avisa a todos los jugadores.

### Casa, camas y muebles

`House` le asigna una cama a cada jugador. Primero intenta donde la dejó la última vez; si no, usa la primera posición libre de las del editor de mapas o las de `[house]`. Para dormir, el jugador se acuesta en su cama; despierta ahí al empezar el día.

`Decorations` guarda los muebles colocados en la casa y la granja, con su tamaño en baldosas de `house.furniture`. `GameWorld` decide si se puede poner un mueble en un lugar: que no choque con otros muebles, camas, cofres ni tierra arada. Los muebles se pueden mover y volver a guardar en el inventario, y las camas también se pueden mover.

### Cheats

Los cheats llegan como `CHEAT` y los aplica `GameWorld::apply_cheat` en el servidor: cambiar vida y energía, sumar o restar oro, completar un set o todo el centro comunitario, pasar al siguiente nivel de la mina, y regar todos los cultivos o atender a todos los animales. Después el loop manda el estado actualizado.

## Guardado

`GameSaver` guarda una partida en `saves/<código>.sav`, en formato binario propio. Primero va el encabezado (`SaveHeader`: código, nombre de la partida, archivo del mapa y si es multijugador) y después el `WorldSave`: día, jugadores, tierra arada, loot, cofres, animales, muebles, camas, estado del mercado y progreso del centro comunitario. El estado de la mina no se guarda: los niveles se vuelven a poblar.

Para no dejar un archivo a medio escribir si el servidor se corta, se escribe en `<código>.sav.tmp` y después se renombra. `read_header` lee solo el encabezado, para listar las partidas sin cargarlas enteras.

Se guarda en estos momentos:

- Cuando un jugador entra o sale.
- Cuando se activa el multijugador.
- Al empezar cada día.
- Cuando termina el loop: la partida quedó vacía o se cerró el servidor.
