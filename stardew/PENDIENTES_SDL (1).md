# Pendientes de SDL

Estado al commit `02d2e9a` ("Mergeo con lui"). El servidor y el protocolo de todo lo que sigue ya están hechos y probados contra el servidor real; lo que falta es del lado de SDL (`sdl_src/`) y, en algún caso, un ajuste chico en `client_src/`.

Está ordenado por prioridad: primero lo que rompe la demo, después lo que pidió el corrector y al final lo opcional.

## Resumen

| # | Qué | Prioridad | Archivos principales |
| --- | --- | --- | --- |
| 1 | El cliente se cae al tener un ítem sin sprite | Urgente | `texture_manager.cpp`, `inventory_renderer.cpp` |
| 2 | Jugadores y mobs se dibujan con el sprite de un NPC | Urgente | `camera_renderer.cpp` |
| 3 | Dibujar y levantar el loot (drops) | Corrector | `output_handler.cpp`, `game_state.*`, `camera_renderer.cpp`, `input_handler.cpp` |
| 4 | Sprite propio de cada mob | Corrector | `camera_renderer.*`, `sdl_constants.h` |
| 5 | Dibujar la skin de los jugadores en el juego | Corrector | `dtos.h`, `game_state.cpp`, `camera_renderer.cpp` |
| 6 | Fondo propio de cada zona | Corrector | `camera_renderer.cpp`, `sdl_constants.h` |
| 7 | Música y sonido | Corrector | nuevo |
| 8 | Verificar el cierre cuando se cae el servidor | Corrector | `game.cpp`, `output_handler.cpp` |
| 9 | Respuesta de `INVENTORY` | Menor | `output_handler.cpp` |
| 10 | Comandos de la tienda con parámetros | Menor | `input_handler.cpp` |
| 11 | Historial de chat | Opcional | `game_state.*`, `ui_renderer.cpp` |
| 12 | Barra de vida de los mobs | Opcional | `camera_renderer.cpp` |

---

## 1. El cliente se cae al tener un ítem sin sprite (urgente)

`InventoryRenderer::render_inventory_items` carga `assets/img/Tools/item_<id>.png` para cada slot. Solo existen `item_1.png` a `item_4.png` (las herramientas del kit).

Cuando el jugador recibe cualquier otro ítem, `TextureManager::get_texture` hace `IMG_Load`, que devuelve `nullptr`, y `SDL2pp::Surface` tiene un `assert(surface)`: el cliente aborta. Esto pasa hoy mismo comprándole un huevo a Marnie o una semilla a Pierre, y va a pasar al levantar loot.

Ítems que pueden aparecer en el inventario (ids en `protocol_constants.h`):

| Id | Ítem | Id | Ítem |
| --- | --- | --- | --- |
| 1–4 | Pico, regadera, pala, espada (tienen sprite) | 20–23 | Frutilla, cebolla, papa, calabaza |
| 5 | Cama | 30–33 | Carbón, lapislázuli, plata, oro |
| 6 | Cofre | 40 | Leche |
| 10–13 | Semillas de frutilla, cebolla, papa, calabaza | 41 | Huevo |

Qué hacer:

1. **En `TextureManager::get_texture`:** si `IMG_Load` devuelve `nullptr`, no construir el `Surface`. Devolver una textura de reemplazo (por ejemplo `assets/img/Tools/missing.png`, o un cuadrado de color) en vez de abortar. Así ningún sprite faltante vuelve a tirar el cliente.
2. **Sprites reales:** agregar los `item_<id>.png` que faltan. Las semillas, los cultivos, los minerales, la leche y el huevo están en los tilesets de `assets/img/Farm/` y `assets/img/Caverns/`. La cama y el cofre están en `assets/img/Farm/Environment/Tilesets_Furniture.png`.

## 2. Jugadores y mobs se dibujan con el sprite de un NPC (urgente)

`CameraRenderer::texture_path_for_entity` decide el sprite solo mirando `entity.id`, sin mirar `entity.type`. Como los NPC usan los ids 0 a 3 (`NPC_MARNIE = 0`, `NPC_CLINT = 1`, `NPC_PIERRE = 2`, `NPC_ROBIN = 3`):

- el jugador con id 0 se ve como Marnie, el 1 como Clint, y así;
- el esqueleto (id 0) se ve como Marnie y el orco (id 1) como Clint.

Hay que mirar el tipo primero: el `switch` por id solo vale para `ENTITY_TYPE_NPC`. Los jugadores usan su sprite (ver punto 5) y los mobs el suyo (ver punto 4).

## 3. Dibujar y levantar el loot (drops)

El servidor guarda los ítems tirados en el piso por zona y deja levantarlos. En SDL no hay nada de esto todavía.

> El servidor todavía no suelta loot cuando muere un mob (falta llamar a `drop_item` en `GameWorld::attack_enemy`). El protocolo ya funciona: se probó con un drop creado a mano.

### Mensajes

**`SERVER_IMPULSE / LOOT_UPDATE`** (servidor → cliente)

- Trae `response.loot`: **todo** el loot de tu zona, no solo lo que cambió. Hay que reemplazar la lista entera cada vez, igual que `update_world` con las entidades.
- Llega después de cada snapshot `MAP` (al entrar a una zona, al empezar el día, etc.) y cada vez que alguien de la zona levanta algo.
- Cada elemento es un `LootDTO`:

| Campo | Para qué |
| --- | --- |
| `loot_id` | Identifica el drop; es lo que se manda para levantarlo |
| `item_id` | Qué ítem es (sprite, ver punto 1) |
| `quality` | Calidad (0 a 4) |
| `quantity` | Cuántas unidades |
| `pos_x`, `pos_y` | Dónde dibujarlo, en coordenadas del mundo |

**`INTERACT / LOOT`** (cliente → servidor)

```cpp
OperationDTO{.domain = INTERACT, .action = LOOT, .target_id = loot_id}
```

El serializer ya existe. El servidor valida que el drop sea de tu zona y que estés a **48 px o menos en cada eje** (`pos_x` / `pos_y` del jugador contra los del drop).

**`INTERACT / LOOT`** (respuesta, servidor → cliente)

| Campo | Contenido |
| --- | --- |
| `status` | `STATUS_OK` si levantaste algo, `STATUS_ERROR` si no (no existe, lejos o inventario lleno) |
| `target_id` | El `loot_id` |
| `items` | Tu inventario actualizado |

El deserializer ya existe. Si el inventario no tiene lugar para todo, lo que sobra queda en el piso y llega en el próximo `LOOT_UPDATE`.

### Qué hacer

1. **`GameState`:** guardar `std::vector<LootDTO> loot` con su mutex, y agregar `set_loot` y `get_loot`.
2. **`OutputHandler`:**
   - con `SERVER_IMPULSE / LOOT_UPDATE`, llamar a `game_state.set_loot(response.loot)`;
   - con `INTERACT / LOOT`, llamar a `game_state.update_inventory(my_id, response.items)`.
3. **`CameraRenderer`:** dibujar cada drop en `pos_x - camera.x`, `pos_y - camera.y` con el sprite de su `item_id`. Va después del fondo y antes de los jugadores.
4. **`InputHandler`:** una forma de levantarlo. Por ejemplo, una tecla que busque el drop más cercano y mande `INTERACT / LOOT` con su `loot_id`, o un click sobre el drop.

## 4. Sprite propio de cada mob

Los mobs llegan con `entity.type == ENTITY_TYPE_MONSTER` y `entity.kind` (constantes `MONSTER_*`). Hoy pasan por `render_pj`, que recorta como si fueran NPCs. Sus hojas de sprites tienen otro formato (una fila de cuadros con mucho margen transparente), así que conviene una función propia, `render_enemy`, como `render_bed`.

Recortes del primer cuadro de cada hoja, ya medidos (solo la parte con dibujo):

| `kind` | Archivo | x | y | ancho | alto |
| --- | --- | --- | --- | --- | --- |
| `MONSTER_SKELETON` | `assets/img/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_idle.png` | 7 | 14 | 15 | 15 |
| `MONSTER_ORC` | `assets/img/Caverns/Enemies/Orcs/Orc_Idle.png` | 44 | 42 | 22 | 15 |
| `MONSTER_VAMPIRE_FEMALE` / `MONSTER_VAMPIRE_MALE` | `assets/img/Caverns/Enemies/Vampire/enemies-vampire_idle.png` | 7 | 13 | 12 | 16 |
| `MONSTER_SKULL` | `assets/img/Caverns/Enemies/Skull/Idle/v1/skull_v1_1.png` | 0 | 0 | 16 | 16 |

Se dibujan al doble (`ENEMY_DRAW_SCALE = 2`), igual que el jugador. Hay un solo set de vampiro, así que los dos se ven iguales.

Hoy en la cueva hay un esqueleto y un orco. Se mueven solos y llegan por `SERVER_IMPULSE / ENTITY_UPDATE`, que ya se procesa con `update_entities`. Si un mob muere, llega un snapshot `MAP` sin él y desaparece solo.

## 5. Dibujar la skin de los jugadores en el juego

La skin (6 capas: cuerpo, pantalón, remera, accesorio, pelo y sombrero) ya viaja en el `EntityDTO` de cada jugador, pero `to_render` la descarta, porque `EntityRender` no tiene ese campo.

1. **`EntityRender` (`common_src/dtos.h`):** agregar `std::vector<SkinLayerDTO> skin;`.
2. **`to_render` (`game_state.cpp`):** copiar `entity.skin`.
3. **`update_entities` (`game_state.cpp`):** la skin viaja **solo en el snapshot `MAP`**, no en `ENTITY_UPDATE` (se manda sin skin para ahorrar bytes). Por eso, al actualizar una entidad que ya existe, hay que conservar la skin que tenía en vez de pisarla con un vector vacío:

   ```cpp
   EntityRender& current = entities[render_id_for(entity)];
   auto skin = std::move(current.skin);
   current = to_render(entity, direction_to_state(entity.direction));
   if (current.skin.empty())
       current.skin = std::move(skin);
   ```

4. **`CameraRenderer`:** para `ENTITY_TYPE_PLAYER`, dibujar las 6 capas en orden de `layer_id` (0 = cuerpo abajo, 5 = sombrero arriba), cada una con el recorte de su `custo_id` y la dirección. Las hojas son las mismas que usa el lobby, en `assets/img/Characters/StardewValley/` (`Farmer Base`, `Pants`, `Shirts`, `Accessories`, `Hairstyles`, `Hats`). Los recortes por `custo_id` ya están resueltos en `client_src/lobby/SkinRender.cpp`: conviene usar la misma cuenta.

## 6. Fondo propio de cada zona

Todas las zonas usan `BACKGROUND_PATH` (`assets/img/map/map.jpg`). La zona actual viene en el snapshot: `response.action` del mensaje `MAP` es `FARM`, `MARKET`, `HOME`, `CAVE` o `COMMUNITY_CENTER`. Hay que guardarla en `GameState` y elegir el fondo según la zona. En `assets/img/Farm/Environment/` hay, por ejemplo, `Interior.png` y `House.png`.

Las camas (casa), la tierra arada (granja), los NPC (mercado) y los mobs (cueva) ya llegan con posiciones pensadas para cada zona.

## 7. Música y sonido

SDL2_mixer ya se descarga como dependencia en el `CMakeLists.txt` raíz, pero no se usa en ningún lado y no hay archivos de audio en `assets/`. Faltan:

- los archivos (música por zona y efectos, por ejemplo golpe, comprar o levantar);
- inicializar el mixer y reproducirlos.

El servidor ya responde `SETTINGS / SOUND_CONTROL` y `SETTINGS / MUSIC_CONTROL` (sube o baja según `sub_action`), por si quieren controlar el volumen desde el juego.

## 8. Verificar el cierre cuando se cae el servidor

Hoy, si se cae el servidor, el `ClientReceiver` cierra la cola de entrada, `OutputHandler::process_messages` atrapa el `ClosedQueue` y pone `running = false`, y después `Game::close_everything` hace los `join`. En teoría cierra bien, pero no se probó.

1. Cerrar el servidor con un cliente en partida y confirmar que el cliente se cierra sin colgarse.
2. Correr el cliente con `valgrind --leak-check=full` en los dos casos (salir normal y caída del servidor). El corrector pidió "sin leaks".

## 9. Respuesta de `INVENTORY` (menor)

Al usar un ítem (espacio con el slot elegido), el servidor responde `INTERACT / INVENTORY` con `status`, el slot y el inventario. El handler de `INTERACT` en `OutputHandler` no la procesa. Hoy no se nota, porque detrás llegan un `STATS_UPDATE` y, si cambió algo, un snapshot. Lo correcto es actualizar el inventario con `response.items`.

Si `status` es `STATUS_ERROR`, la acción no se hizo (no había mob cerca, la tierra ya estaba arada, etc.). El texto del error todavía no viaja en el protocolo; por ahora se puede mostrar un mensaje genérico.

## 10. Comandos de la tienda con parámetros (menor)

En la ventana del comerciante, hacer click en un comando manda su texto tal cual. Para `/consultar_catalogo` está bien, pero `/comprar <producto> <cantidad>` llega con los `<...>` literales y el servidor responde que no vende ese producto.

Para los comandos que tienen `<...>`, el click debería abrir el chat con el comando escrito (por ejemplo `/comprar `) para que el jugador complete el resto, en vez de mandarlo.

Formato de los comandos, por si sirve para armar algo mejor:

```
/consultar_catalogo
/comprar <item> <cantidad>     ej: /comprar semilla_papa 5
/vender <item> <cantidad>      ej: /vender huevo 2
```

Nombres de ítems: `semilla_frutilla`, `semilla_cebolla`, `semilla_papa`, `semilla_calabaza`, `frutilla`, `cebolla`, `papa`, `calabaza`, `carbon`, `lapislazuli`, `plata`, `oro`, `leche`, `huevo`, `cama`, `cofre`.

## 11. Historial de chat (opcional)

`GameState` guarda un solo `chat_message`, así que cada mensaje nuevo tapa al anterior (por ejemplo, el catálogo queda tapado por el aviso de que alguien se fue a dormir). Se podría guardar los últimos N mensajes y dibujarlos apilados con `render_chat_box`, que ya corta en varias líneas y devuelve dónde termina por arriba.

## 12. Barra de vida de los mobs (opcional)

`entity.hp` ya viene en cada `ENTITY_UPDATE` cuando un mob recibe daño. La vida máxima no viaja para los mobs (sí para los jugadores, en `max_hp`), pero se puede tomar el valor del config del servidor: esqueleto 40, orco 60, vampiro mujer 80, vampiro hombre 100.
