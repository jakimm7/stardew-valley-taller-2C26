# Refactors pendientes del servidor

Relevamiento del código de `server_src/` al commit `02d2e9a` ("Mergeo con lui"). Ninguno de estos puntos es un bug que rompa el juego hoy: son cambios para que agregar lo que falta (cultivos, cofres, rocas, más mobs) no siga complicando el código.

Cada punto dice dónde está el problema, por qué molesta y qué se propone. Al final hay un orden sugerido.

## Resumen

| # | Refactor | Esfuerzo | Toca el protocolo |
| --- | --- | --- | --- |
| 1 | Una sola tabla de ítems | Bajo | No |
| 2 | Eventos del mundo hacia el `GameLoop` | Medio | No |
| 3 | Helpers para armar respuestas | Bajo | No |
| 4 | Datos y aparición de los mobs en el config | Bajo | No |
| 5 | Un solo cálculo de cercanía | Bajo | No |
| 6 | Zonas fijas en el `GameLoop` | Bajo | No |
| 7 | Dispatcher en `GameLoop::handle_operation` | Bajo | No |
| 8 | Unificar los cheats en un solo dominio | Medio | Sí |
| 9 | Comandos del comerciante como lista | Bajo | Sí |
| 10 | Versión en el formato del guardado | Bajo | No (formato de archivo) |
| 11 | Dividir `GameWorld` en sistemas | Alto | No |
| 12 | `ConfigLoader` repetitivo | Bajo | No |

---

## 1. Una sola tabla de ítems

**Dónde:** `server_src/game/model/item.cpp`.

**Problema:** lo que el servidor sabe de cada ítem está repartido en cinco lugares, cuatro de ellos `switch` sobre el id (26 `case ITEM_...` en el archivo):

| Función | Qué responde |
| --- | --- |
| `item_category(type)` | Si es herramienta, semilla, cultivo, etc. |
| `is_starter_item(type)` | Si no se puede vender ni sacar del inventario |
| `unit_sell_price(item, prices)` | Precio de venta según `[prices]` |
| `item_name(type)` / `item_from_name(name)` | Nombre para los comandos y el config (tabla `ITEM_NAMES`) |

Agregar un ítem obliga a tocar todos estos lugares, y si alguno se olvida no hay error de compilación: el ítem simplemente no se vende, o no tiene nombre, o queda con la categoría equivocada. Cultivos, cofres y minerales van a sumar muchos ítems.

**Propuesta:** una tabla con una fila por ítem, y las cinco funciones pasan a ser búsquedas en ella.

```cpp
struct ItemInfo {
    uint16_t id;
    const char* name;                      // "semilla_papa"
    ItemCategory category;                 // TOOL, SEED, CROP, MINERAL, ANIMAL_PRODUCT, FURNITURE
    bool starter;                          // kit inicial: no se vende ni se saca
    uint16_t PricesConfig::* sell_price;   // campo de [prices]; nullptr si no se vende
};

constexpr ItemInfo ITEMS[] = {
    {ITEM_SWORD, "espada", ItemCategory::TOOL, true, nullptr},
    {ITEM_POTATO_SEED, "semilla_papa", ItemCategory::SEED, false, nullptr},
    {ITEM_POTATO, "papa", ItemCategory::CROP, false, &PricesConfig::potato},
    // ...
};

const ItemInfo* find_item(uint16_t id);
```

`unit_sell_price` queda en `prices.*info->sell_price * quality_multiplier(quality)`.

**Bonus:** para los cultivos se puede agregar en la misma fila qué cultivo da cada semilla, en vez de otro `switch` más.

## 2. Eventos del mundo hacia el `GameLoop`

**Dónde:** `server_src/game/game_world.h/.cpp` y `GameLoop::update_game_state`.

**Problema:** `GameWorld` le avisa al `GameLoop` lo que pasó en cada vuelta con cinco mecanismos distintos, cada uno con su getter y su propia regla de cuándo se limpia:

| Miembro | Se limpia en | Lo lee el loop con |
| --- | --- | --- |
| `minute_is_10_multiple` | `update` (se recalcula) | `is_minute_10_multiple()` |
| `new_day_started` | `update` | `is_new_day()` |
| `fainted_at_night` | `update` | `build_night_faint_notices()` |
| `hurt_players` | `enemies_attack` | `get_hurt_players()` |
| `zone_changed` | `use_item` | `has_zone_changed()` |

Ninguno se nota mal hoy, pero cada sistema nuevo agrega su flag. Además `zone_changed` solo se limpia en `use_item`, así que si otra acción lo prende y nadie lo lee, el próximo uso de ítem va a mandar un snapshot que no correspondía. Este tipo de error es difícil de encontrar.

**Propuesta:** que `GameWorld` junte lo que pasó en una lista de eventos, y que el loop la vacíe y la procese en un solo lugar.

```cpp
struct WorldEvents {
    bool time_changed = false;
    bool new_day = false;
    std::vector<std::string> fainted_at_night;
    std::unordered_set<uint16_t> hurt_players;
    std::unordered_set<uint8_t> changed_zones;   // zonas que necesitan snapshot
};

WorldEvents GameWorld::take_events();   // devuelve lo acumulado y lo limpia
```

Las acciones de los jugadores (usar un ítem, levantar loot) y `update` agregan a la misma estructura. El loop hace un `take_events()` por vuelta, así que no queda ningún flag que alguien se olvide de limpiar.

## 3. Helpers para armar respuestas

**Dónde:** 25 lugares arman un `ServerResponseDTO` a mano: 16 en `game_world.cpp`, 2 en `npc.cpp`, 2 en `player.cpp`, 2 en `lobby_handler.cpp`, 2 en `receiver_handler.cpp` y 1 en `game_session.cpp`.

**Problema:** casi todos empiezan igual:

```cpp
ServerResponseDTO response{};
response.domain = INTERACT;
response.action = LOOT;
response.status = STATUS_ERROR;
response.message = "...";
```

Es ruido, y es fácil olvidarse un campo. Ya pasó: `build_movement_dto` mandaba `status` en 0 (error) porque nadie lo cargaba.

**Propuesta:** un archivo chico, `server_src/game/responses.h`:

```cpp
ServerResponseDTO make_response(uint8_t domain, uint8_t action, uint8_t status = STATUS_OK);
ServerResponseDTO error_response(uint8_t domain, uint8_t action, const std::string& message);
```

Es lo mismo que ya se hizo en `LobbyHandler` con `ok_response` y `fail`.

## 4. Datos y aparición de los mobs en el config

**Dónde:** constructor de `GameWorld` y `GameWorld::melee_damage`.

**Problema:**

- Los mobs se crean a mano en el constructor, con id, tipo, zona y posición fijos (un esqueleto en (200, 200) y un orco en (300, 200), en la cueva). Para agregar o mover uno hay que recompilar.
- Lo de cada tipo de mob se busca de formas distintas: la vida en el constructor (`cfg.enemies.skeleton.hp`), el daño con un `switch` en `melee_damage`, y el día que suelten loot va a hacer falta otro `switch` más.

**Propuesta:**

1. Un mapa de tipo a stats, armado una vez al cargar el config:

   ```cpp
   struct EnemyStats { uint16_t hp; uint16_t damage; /* drop, velocidad... */ };
   std::unordered_map<uint8_t, EnemyStats> stats_by_kind;   // MONSTER_* -> stats
   ```

   `melee_damage(kind)` pasa a ser `stats_by_kind.at(kind).damage`.

2. La lista de mobs en el TOML:

   ```toml
   [[enemies.spawns]]
   kind = "skeleton"
   zone = "cave"
   x = 200
   y = 200
   ```

   El constructor recorre esa lista. Sirve también para que reaparezcan cada día, si se decide.

## 5. Un solo cálculo de cercanía

**Dónde:** `NPC::is_near`, `Enemy::is_near` y `GameWorld::pick_up_loot`.

**Problema:** la misma cuenta ("estar a menos de N en cada eje") está escrita tres veces:

```cpp
// npc.cpp y enemy.cpp, casi iguales
return std::abs(px - pos_x) <= range && std::abs(py - pos_y) <= range;

// game_world.cpp, pick_up_loot, inline
std::abs(drop->pos_x - player.get_x()) <= LOOT_PICKUP_RANGE &&
std::abs(drop->pos_y - player.get_y()) <= LOOT_PICKUP_RANGE;
```

Además todas comparan la esquina superior izquierda de cada cosa, y los sprites miden distinto (el jugador 31×62, una cama 32×64, un orco unos 44×30). Un mob debajo del jugador queda "más lejos" que uno arriba a la misma distancia visual. Mientras tanto, `Player::facing_tile` ya usa el centro y los pies del jugador, así que hoy conviven dos criterios.

**Propuesta:** un helper de geometría y un criterio único para el punto de referencia de cada entidad (por ejemplo, los pies).

```cpp
struct Position { int x; int y; };
bool within_range(Position a, Position b, int range);   // misma regla en todo el servidor
```

`Player`, `Enemy`, `NPC`, `LootDrop` y `Bed` exponen su posición de referencia, y todos los chequeos usan `within_range`.

## 6. Zonas fijas en el `GameLoop`

**Dónde:** `GameLoop::update_game_state` y `GameLoop::handle_new_day`.

**Problema:**

- Los movimientos de los mobs solo se mandan a la cueva: `world.build_enemy_update(CAVE)` está fijo. Si mañana hay un mob en la granja, se mueve en el servidor pero nadie lo ve.
- La lista de zonas `{FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}` aparece escrita en `handle_new_day`, y la misma lista está en los serializadores de `MAP`.

**Propuesta:**

- Una constante `ALL_ZONES` en `protocol_constants.h`, usada en todos lados.
- Que `build_enemy_update` devuelva un mensaje por zona con cambios (`std::map<uint8_t, ServerResponseDTO>`), y que el loop mande cada uno a su zona.

## 7. Dispatcher en `GameLoop::handle_operation`

**Dónde:** `GameLoop::handle_operation` (unas 88 líneas).

**Problema:** el `switch` por dominio mezcla niveles de detalle:
- algunos casos llaman a una función (`handle_interact`, `handle_leave`);
- otros tienen la lógica adentro: el ruteo del chat completo y los tres cheats, que son casi iguales entre sí.

Es el único lugar del servidor que todavía usa un `switch` grande, cuando los serializadores, el `LobbyHandler` y el `ReceiverHandler` ya usan dispatchers.

**Propuesta:** el mismo patrón que el resto.

```cpp
std::unordered_map<uint8_t, std::function<void(uint16_t, const OperationDTO&)>> domain_handlers;
// MOVEMENT -> handle_movement, MAP -> handle_zone_change, INTERACT -> handle_interact,
// CHAT -> handle_chat, SETTINGS -> handle_settings
```

Y el chequeo de "si quedó inconsciente, desmayarlo" del final queda en un solo lugar, después del dispatch.

## 8. Unificar los cheats en un solo dominio (toca el protocolo)

**Dónde:** `protocol_constants.h` (dominios `DECREASE_HP = 7`, `DECREASE_ENERGY = 8`, `INCREASE_GOLD = 9`), `server_deserializer.*`, `server_serializer.*`, `server_protocol.cpp`, `game_loop.cpp` y `game_world.*`.

**Problema:** cada cheat es un dominio entero del protocolo. Del lado del servidor eso son:

- 6 clases casi vacías: `DecreaseLife_SD/_SS`, `DecreaseEnergy_SD/_SS` e `IncreaseGold_SD/_SS`;
- 3 `case` en `handle_operation`;
- 3 funciones en `GameWorld` (`decrease_player_hp`, `decrease_player_energy`, `increase_player_gold`).

En el cliente hay otras 6 clases equivalentes. Y para la entrega final hay que acordarse de sacar todo esto.

**Propuesta:** un solo dominio `CHEAT`, con la acción como tipo de cheat (`CHEAT_HP`, `CHEAT_ENERGY`, `CHEAT_GOLD`), una clase de cada lado y un solo `case`. Otra opción: usar el modo `CHEAT` del chat, que ya existe y ya llega al servidor (`/vida`, `/oro`), sin ningún dominio propio.

Requiere cambiar también el cliente (`InputHandler` y sus serializers).

## 9. Comandos del comerciante como lista (toca el protocolo)

**Dónde:** `NPC::build_greeting_dto` (`npc.cpp`).

**Problema:** el saludo arma un solo texto: `greeting + " Comandos:" + " /consultar_catalogo /comprar ..."`. El cliente, para armar la ventana de la tienda, busca `" Comandos:"` en ese texto y lo corta a mano. Si alguien cambia esa frase en el servidor, la tienda queda sin comandos y no hay ningún error que lo avise.

**Propuesta:** mandar el saludo y los comandos por separado.

- `ServerResponseDTO`: agregar `std::vector<std::string> commands`.
- `DtoCodec`: agregar `send_strings` / `receive_strings`.
- `Interact_SS` y `Interact_CD`: mandar y leer la lista en la respuesta de `MERCHANT`.
- En el cliente, `OutputHandler` usa `response.commands` directo y se borran unas 25 líneas de parseo.

## 10. Versión en el formato del guardado

**Dónde:** `server_src/game/game_saver.*`.

**Problema:** el archivo `.sav` no tiene versión. Cada vez que se le agrega un campo (pasó con la tierra arada), los guardados viejos pasan a fallar al leerse y el servidor los descarta como "corruptos". Con cultivos, loot y cofres va a volver a pasar varias veces.

**Propuesta:** escribir un número de versión al principio del header.

```cpp
constexpr uint8_t SAVE_VERSION = 2;
```

Al leer:

- si coincide, se lee normal;
- si es menor, se leen los campos que existían en esa versión y el resto queda con valores por defecto (por ejemplo, sin tierra arada);
- si no se reconoce, se descarta con un mensaje claro ("guardado de una versión anterior") en vez de "corrupto".

## 11. Dividir `GameWorld` en sistemas

**Dónde:** `server_src/game/game_world.h/.cpp`: 598 líneas y 48 funciones.

**Problema:** `GameWorld` maneja todos los sistemas del juego a la vez. Agrupando sus funciones:

| Sistema | Funciones |
| --- | --- |
| Jugadores | `add_player`, `remove_player`, `has_player`, `get_player_zone`, `players_in_zone`, `move_player`, `change_zone`, `get_player_name`, `get_active_players`, `build_player_update`, `build_stats_update(s)` |
| Día y descanso | `update`, `all_players_ready`, `restore_players_stats`, `unconscious_players`, `wake_up_players`, `return_player_to_farm`, `player_sleep`, `is_new_day`, `build_time_change`, `build_rest_notice`, `build_night_faint_notices` |
| Comerciantes | `restock_merchants`, `talk_to_npc`, `send_npc_command` |
| Mobs | `enemies_attack`, `melee_damage`, `attack_enemy`, `build_enemy_update`, `get_hurt_players` |
| Loot | `drop_item`, `build_loot_update`, `pick_up_loot` |
| Uso de ítems y granja | `use_item`, `use_tool`, `till_soil` |
| Guardado | `build_save`, `load_save` |
| Cheats | `decrease_player_hp`, `decrease_player_energy`, `increase_player_gold` |
| Varios | `build_zone_snapshot`, `build_player_chat`, `has_zone_changed`, `is_player_unconscious`, `is_player_sleeping`, `is_minute_10_multiple` |

Cada sistema nuevo (cultivos, cofres, rocas, animales) va a sumar más funciones al mismo archivo.

**Propuesta:** una clase por sistema, y que `GameWorld` solo las coordine y arme los snapshots.

| Clase | Qué contiene |
| --- | --- |
| `EnemySystem` | Los mobs, el paseo, el ataque, recibir daño y lo que sueltan al morir |
| `LootSystem` | El loot del piso, `drop_item`, `build_loot_update` y `pick_up_loot` |
| `MerchantSystem` | Los comerciantes, la rotación diaria y los comandos |
| `FarmLand` (ya existe) | El arado; cuando lleguen, también cultivos y riego |

Conviene hacerlo **después** de los puntos 2, 3 y 5, porque esos ya sacan buena parte de la repetición, y de a un sistema por vez, probando entre medio. Es el cambio más grande y el que más conflictos de merge puede generar si otra persona está tocando `game_world.cpp` al mismo tiempo.

## 12. `ConfigLoader` repetitivo

**Dónde:** `server_src/config/config_loader.cpp` (217 líneas).

**Problema:** cada valor se lee con su propia línea. `load_prices` son 17 líneas con la misma forma (`cfg.coal = require<uint16_t>(section, "coal");`), y lo mismo pasa con las posiciones de los NPC. Para agregar un precio hay que tocar el struct, el loader y el TOML.

**Propuesta:** si se hace el punto 1, los precios pueden leerse recorriendo la tabla de ítems (`[prices]` indexado por el nombre del ítem), sin una línea por precio. Para el resto alcanza con helpers como el `position(name)` que ya existe en `load_npcs`. Es el de menos impacto de la lista.

---

## Orden sugerido

1. **Puntos 1 y 3** (tabla de ítems, helpers de respuestas): chicos, sin riesgo, y facilitan todo lo que viene (cultivos, loot de los mobs).
2. **Punto 10** (versión del guardado): antes de agregar cultivos al archivo, para no volver a romper los guardados.
3. **Puntos 2, 5 y 6** (eventos, cercanía, zonas): ordenan cómo se comunican `GameWorld` y `GameLoop`.
4. **Puntos 4, 7 y 9:** de a uno, cuando se toque esa parte.
5. **Punto 8** (cheats): antes de la entrega final, que es cuando hay que sacarlos o dejarlos prolijos.
6. **Punto 11** (dividir `GameWorld`): al final, de a un sistema por vez.
