# Editor de mapas

Programa aparte (`taller_editor`, Qt) para crear y editar los mundos del juego. Su único producto es un archivo `maps/<mundo>.toml`, que el servidor carga al arrancar y le manda al cliente.

Este README es la guía rápida. El funcionamiento interno y las decisiones de diseño están en [`docs/editor_documentacion.md`](../docs/editor_documentacion.md).

---

## 1. Compilar y ejecutar

```bash
cmake -S . -B build
cmake --build build --target taller_editor
./build/taller_editor
```

- El editor busca `assets/tiles.toml`, `assets/img/` y `maps/` con rutas absolutas que fija CMake, así que se puede lanzar desde cualquier carpeta.
- Para compilar solo editor y servidor: `-DTALLER_CLIENT=OFF -DTALLER_TESTS=OFF`.
- Si `tiles.toml` es inválido, el editor muestra el error y no arranca.

---

## 2. Cómo se usa

1. **Nuevo mundo** crea todas las zonas obligatorias, vacías: `farm`, `town`, `home`, `market`, `community_center` y `mine_1` … `mine_10`.
2. Se elige una zona en la lista. La paleta muestra solo lo que se permite en ese tipo de zona.
3. Se elige un elemento de la paleta y se hace click en el mapa:
   - **suelo y objetos:** se pintan celda por celda; se puede arrastrar;
   - **entidades:** se colocan con su huella; las únicas (`unique`) se mueven en vez de duplicarse;
   - **Herramienta: spawn:** marca dónde aparece el jugador en la zona (círculo amarillo **S**);
   - **Herramienta: borrar** o click derecho: borra el objeto o la entidad; si no había nada, vuelve al suelo por defecto.
4. **Ver colisión** pinta de rojo las celdas que no se pueden caminar.
5. **Guardar** valida todo. Si falta algo, muestra la lista completa de errores y no guarda. Si está bien, genera los warps (violeta, **W**), calcula la colisión y escribe el `.toml`.
6. **Abrir** carga un `.toml`. Si no cumple las reglas, se abre igual con un aviso, para poder arreglarlo.

### Qué tiene que tener un mapa válido

| Zona | Entidades obligatorias (exactamente una de cada una) |
|---|---|
| `farm` | `cabin`, `to_town` |
| `town` | `market`, `community_center`, `to_farm`, `mine_entrance` |
| `market` | `npc_marnie`, `npc_clint`, `npc_pierre`, `npc_robin` |
| `mine_1` … `mine_9` | `ladder_up`, `ladder_down` |
| `mine_10` | `ladder_up` |

Además, el spawn de cada zona y la celda donde se aparece al cruzar cada warp tienen que ser caminables.

### Cómo se conectan las zonas

Los warps **no se colocan a mano**. Se colocan *portales* (entidades) y, al guardar, el editor genera los warps de ida y vuelta:

| Portal | ⇄ | Destino |
|---|---|---|
| `farm` · `cabin` | ⇄ | `home` |
| `town` · `market` | ⇄ | `market` (interior) |
| `town` · `community_center` | ⇄ | `community_center` (interior) |
| `farm` · `to_town` | ⇄ | `town` · `to_farm` |
| `town` · `mine_entrance` | ⇄ | `mine_1` · `ladder_up` |
| `mine_N` · `ladder_down` | ⇄ | `mine_N+1` · `ladder_up` |

Las minas se encadenan solas por su nivel: el diseñador solo decide **dónde** va cada escalera.

---

## 3. Qué hay en el catálogo (`assets/tiles.toml`)

| Tipo de zona | Suelos | Objetos | Entidades |
|---|---|---|---|
| **farm** | pasto, pasto oscuro, tierra arable, arena, agua, empedrado | arbusto, cercas, piedras, macetas, cajas, barriles, carteles | cabaña, caja de envío, árboles, buzón, espantapájaros, pozo, banco, farol, casa de rancho, portal al pueblo |
| **town** | pasto, pasto oscuro, arena, agua, empedrado | arbusto, cercas, piedras, macetas, cajas, barriles, carteles | mercado, centro comunitario, 10 edificios decorativos (4 casas, herrería, clínica, saloon, biblioteca, Joja Mart, tráiler), fuente, estatua, auto, juegos, árboles, faroles, bancos, portales |
| **interior** | piso de madera, pared de madera, oscuridad | macetas, cuadros, reloj, ventana, cajonera, silla, cajas, candelabro | NPCs, cama, chimenea, alfombra, mesa |
| **mine** | piso, tierra, pared, borde de pared, oscuridad | rocas, carbón, lapislázuli, oro, peñasco, huesos, antorcha, candelabro | escaleras, cofre |

Los animales, los cultivos y los enemigos **no** están en el catálogo. Los crea el servidor durante la partida, no son parte del mapa.

Para agregar contenido nuevo alcanza con sumar una entrada en `tiles.toml`, sin recompilar (ver la documentación, sección 7).

---

## 4. Cómo lo usan el servidor y el cliente

- **Servidor** (`GamesManager::load_maps`): recorre `maps/*.toml`, carga cada uno con `WorldMapIO`, lo valida con `MapValidator::validate_rules()` e ignora, con log, los que no cumplen. Al crear o unirse a una partida, manda el TOML entero al cliente (`map_data`).
- **Cliente:** carga el mapa recibido con `WorldMapIO::load_from_string` y dibuja la zona actual con `TileCatalog`. Se lanza desde `stardew/`, porque abre `assets/tiles.toml` con ruta relativa.
- **Pendiente del servidor:**
  - usar `zone.is_walkable(x, y)` al mover al jugador;
  - aparecer en el spawn de cada zona;
  - cambiar de zona al pisar un warp, ubicando al jugador en `(to_x, to_y) * TILE_SIZE`;
  - ubicar los NPCs con la posición que tienen en el mapa.

---

## 5. Archivos

| Archivo | Qué hace |
|---|---|
| `common_src/map_types.h` | Constantes, zonas y entidades obligatorias, `ZoneKind`, `EntityPlacement`, `Warp` |
| `common_src/zone.h/.cpp` | Una zona: grillas, entidades, warps, spawn, invariantes |
| `common_src/world_map.h/.cpp` | El mundo: lista de zonas y datos generales |
| `common_src/world_map_io.h/.cpp` | Leer y escribir el `.toml` del mapa |
| `common_src/toml_read.h/.cpp` | Leer campos TOML con rango y mensajes claros |
| `common_src/catalog_types.h` | Datos del catálogo: `TileDef`, `EntityDef`, `SpriteRef`, autotiles |
| `common_src/tile_catalog.h/.cpp` | Cargar `assets/tiles.toml` y buscar tiles y entidades |
| `common_src/map_validator.h/.cpp` | Reglas de un mapa válido (las usan el editor y el servidor) |
| `common_src/collision_calculator.h/.cpp` | Calcular qué celdas bloquean |
| `editor/main.cpp` | Cargar el catálogo y abrir la ventana |
| `editor/editor_window.h/.cpp` | Ventana: paneles, paleta, nuevo, abrir y guardar |
| `editor/map_canvas.h/.cpp` | Dibujar y editar la zona activa |
| `editor/sprite_loader.h/.cpp` | Recortar sprites de las hojas PNG |
| `editor/world_template.h/.cpp` | Armar el mundo inicial con las zonas obligatorias |
| `editor/warp_generator.h/.cpp` | Generar los warps a partir de los portales |

---

## 6. Checklist del enunciado

| Requisito | Dónde se cumple | Estado |
|---|---|---|
| Programa separado de cliente y servidor | `taller_editor` | ✅ |
| Crear un mundo y nombrarlo | Nuevo mundo + campo de nombre | ✅ |
| Granja con posición de la cabaña | `farm` + `cabin` obligatoria | ✅ |
| Caverna con todos sus niveles | `mine_1` … `mine_10` con escaleras, conectadas por `WarpGenerator` | ✅ |
| Pueblo con mercado, comerciantes y centro comunitario | `town` + `market` + `community_center` + 4 NPCs | ✅ |
| Validar que el mapa sea válido | `MapValidator` al guardar | ✅ |
| Editar mapas ya creados | Abrir (.toml) | ✅ |
| Usar el mapa al crear una partida | servidor: `GamesManager::load_maps` | ✅ |
| Escenarios y música | música y oscuridad por zona | ✅ (la música es texto libre) |
| Descargar mapas del servidor | `map_data` al crear o unirse | ✅ |

**Si sobra tiempo:** deshacer y rehacer, balde y rectángulo, zoom, aviso de cambios sin guardar, elegir la música de una lista.
