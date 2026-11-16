# Pendientes de SDL

## Cofres para guardar items

El servidor y el protocolo ya están completos. Del lado de SDL hoy solo está el dibujo del cofre colocado en la granja:

- `game_state.cpp`: `render_id_for` usa `CHEST_RENDER_ID_OFFSET`.
- `camera_renderer.cpp`: dibuja `chest.png` del tamaño de una baldosa.

Falta la vista del contenido del cofre (el "cambio de contexto").

### Cómo se juega

1. **Comprar:** el cofre se le compra a Robin (`comprar cofre 1`).
2. **Colocar:** con el cofre seleccionado en el inventario y **Espacio**, se coloca en la baldosa de adelante. Solo funciona en la granja y no sobre tierra arada.
3. **Usar:** hay que estar a 48 px o menos (`[storage_chests] interact_range`), medidos desde los pies del jugador.

### Entidad en el snapshot de la granja

```
type = ENTITY_TYPE_CHEST (5)
entity_id = CHEST_ID
pos_x, pos_y = esquina de la baldosa
```

### Mensaje cliente → servidor: `INTERACT / CHEST`

Lo arma el `OperationDTO` y ya lo serializa `Interact_CS`:

```cpp
OperationDTO{.domain = INTERACT,
             .action = CHEST,
             .sub_action = CHEST_OPEN | CHEST_STORE | CHEST_TAKE,
             .target_id = slot,          // STORE: slot del inventario; TAKE: slot del cofre; OPEN: 0
             .sub_target_id = chest_id,  // entity_id del cofre
             .moved_quantity = 0};       // unidades a mover; 0 = todo el slot
```

| Sub-acción | Qué hace |
|---|---|
| `CHEST_OPEN` | Pide el contenido. Mandarlo al abrir la vista del cofre. |
| `CHEST_STORE` | Mueve del slot del inventario al cofre. |
| `CHEST_TAKE` | Mueve del slot del cofre al inventario. |

### Respuesta servidor → cliente: `INTERACT / CHEST`

Ya la deserializa `Interact_CD`:

| Campo | Contenido |
|---|---|
| `status` | `STATUS_OK` o `STATUS_ERROR` |
| `sub_action` | La misma sub-acción que se mandó |
| `target_id` | `chest_id` |
| `chest_items` | Los 30 lugares del cofre (vacíos con `item_id = ITEM_NONE`) |
| `items` | El inventario del jugador, ya actualizado |
| `message` | Motivo del error, o vacío si salió bien |

Mensajes de error posibles:

- "No hay ningun cofre cerca"
- "Ese lugar esta vacio"
- "Las herramientas y la cama no se pueden guardar"
- "El cofre esta lleno"
- "No tenes lugar en el inventario"

### Lo que falta en SDL

1. **Abrir:** detectar que el jugador está cerca de una entidad `ENTITY_TYPE_CHEST`, por ejemplo con una tecla, y mandar `CHEST_OPEN`.
2. **Manejar la respuesta:** en `output_handler.cpp`, dentro de `domain_handlers[INTERACT]`, agregar el caso `response.action == CHEST`:
   - `game_state.update_inventory(my_id, response.items)`;
   - guardar `response.chest_items` para la vista;
   - si `status != STATUS_OK`, mostrar `response.message` en el chat.

   Hoy esa respuesta llega y se ignora, así que el inventario del HUD no se actualiza hasta el próximo snapshot.
3. **La vista:** dos grillas, una con el cofre (30 lugares) y otra con el inventario (9). Al elegir un lugar se manda `CHEST_STORE` o `CHEST_TAKE` con ese slot.
