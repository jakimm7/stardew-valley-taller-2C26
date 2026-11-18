# Pendientes según el enunciado

Recuento de lo que falta para cumplir el enunciado del TP final, comparado con el código de la rama `dev` al 17/11/2026.

Cómo leer las marcas:

- `[ ]` **Falta**: se buscó en el código y no está.
- `[~]` **Parcial**: hay una parte hecha; se indica qué falta.
- `[?]` **Revisar**: existe, pero nadie verificó que cumpla todo lo que pide el enunciado.
- `[x]` **Hecho**: se deja como referencia cuando ayuda a entender lo que falta.

Cada sección indica quién la toca: **servidor** (`server_src/`, `common_src/`), **SDL** (`sdl_src/`), **lobby** (`client_src/lobby/`, Qt) o **entregables**.

## Índice

1. [Orden sugerido](#orden-sugerido)
2. [Mapa: puertas, escaleras y colisiones](#1-mapa-puertas-escaleras-y-colisiones)
3. [Minería](#2-minería)
4. [Centro comunitario](#3-centro-comunitario)
5. [Mazmorra: enemigos y trampas](#4-mazmorra-enemigos-y-trampas)
6. [Granja: cultivos](#5-granja-cultivos)
7. [Granja: animales](#6-granja-animales)
8. [Decoración y Robin](#7-decoración-y-robin)
9. [Regalos](#8-regalos)
10. [Chat y comerciantes](#9-chat-y-comerciantes)
11. [Cliente: interfaz, mapa, sonido y configuración](#10-cliente-interfaz-mapa-sonido-y-configuración)
12. [Lobby](#11-lobby)
13. [Cheats](#12-cheats)
14. [Persistencia](#13-persistencia)
15. [Entregables y requisitos técnicos](#14-entregables-y-requisitos-técnicos)
16. [Ya hecho (referencia)](#ya-hecho-referencia)

---

## Orden sugerido

El orden sigue las dependencias: cada paso usa algo del anterior.

| # | Tarea | Por qué va en este lugar |
|---|---|---|
| 1 | Warps (puertas y escaleras) | Sin esto, la mina de 10 niveles no se recorre como pide el enunciado. |
| 2 | Minería | Parte central del juego; alimenta el set de metales y la manada de orcos. |
| 3 | Centro comunitario y sus 5 sets | Es el final del juego; necesita cultivos con calidad, animales y minerales. |
| 4 | Cheats que faltan | Son cortos y aceleran las pruebas de todo lo anterior. |
| 5 | Calaveras con llamas y trampas | Completa la mazmorra; el set de pelea pide sobrevivir a una calavera. |
| 6 | Riegos por día, recosecha de frutilla, regalos, decoración | Requisitos explícitos pero independientes del resto. |
| 7 | Mapa general, música por zona, volumen | Parte de SDL. |
| 8 | Instalador, documentación y video | No dejarlos para el último día: el instalador cambia rutas en el código. |

---

## 1. Mapa: puertas, escaleras y colisiones

**Toca:** servidor (y editor, si hace falta validar).

Hoy el jugador cambia de zona solo con los atajos F1–F4 (`GO_FARM`, `GO_MARKET`, `GO_HOME`, `GO_MINE`), que el servidor maneja en `GameLoop` llamando a `GameWorld::change_zone`. El formato del mapa ya trae lo necesario, pero el servidor no lo usa.

- [ ] **Usar los `Warp` del mapa.** `common_src/map_types.h` define `Warp {x, y, to_zone, to_x, to_y}`. Cuando el jugador pisa la baldosa de un warp, el servidor tendría que llamar a `change_zone` con la zona y posición destino.
- [ ] **Escalera al nivel siguiente y puerta de salida en cada nivel de la mina.** El enunciado pide 10 niveles (`MINE_LEVELS = 10` en `map_types.h`), siempre se entra por el nivel 1, y cada nivel tiene escalera al siguiente y puerta a la salida.
- [ ] **Entrada a la casa y al pueblo** por puerta, no solo por atajo. Los atajos pueden quedar como cheat.
- [ ] **Colisiones.** El servidor no usa las colisiones del mapa: hoy solo limita la posición al tamaño de la zona (`clamp_position`). El jugador, los enemigos y los animales atraviesan paredes, agua, etc.
- [?] **Spawns variables.** El enunciado pide que la geografía de los niveles no cambie, pero sí los puntos de spawn entre visitas. `LevelSpawner` llena los niveles al entrar y los vacía al quedar sin jugadores (`GameWorld::refresh_mine_levels`). Revisar que los puntos cambien de una visita a otra.

---

## 2. Minería

**Toca:** servidor (lógica y protocolo) y SDL (dibujar piedras y animación).

`server_src/game/model/mineral.h` y `model/minerals/{coal,lapislazuli,silver,gold}` existen pero están vacíos (`//...`). El pico (`ITEM_PICKAXE`) no hace nada.

- [ ] **Piedras con mineral en la mina**, como entidades nuevas (por ejemplo `ENTITY_TYPE_ROCK` con el mineral en `kind`, igual que los animales).
- [ ] **Picar con el pico:** cada golpe gasta energía; cada mineral necesita una cantidad distinta de golpes.
- [ ] **Al romperse, el mineral cae como loot** (reusar `LootDrop`, como los huevos y los cofres de oro).
- [ ] **Clint compra los minerales.** Ya está configurado en `[shop.clint] buys` y los precios en `[prices]`.
- [ ] **Persistencia:** decidir si las piedras picadas se guardan o se regeneran al volver a entrar.

Parámetros del enunciado, a pasar al TOML (por ejemplo una sección `[minerals]`):

| Mineral | Frecuencia | Tiempo para picar | Particularidad | Precio |
|---|---|---|---|---|
| Carbón | alta | poco | — | 10 |
| Lapislázuli | media | medio | 15% de que se rompa y no dé nada | 40 |
| Plata | baja | alto | 10% de que aparezca una manada de orcos | 50 |
| Oro | muy baja | muy alto | solo desde la 5ª sala | 80 |

---

## 3. Centro comunitario

**Toca:** servidor (lógica, protocolo, guardado), SDL (pantalla final, vista de los sets).

Es el objetivo del juego: **el juego termina cuando se completan todos los sets**. Las clases `Set`, `CropSet`, `MetalSet`, `AnimalProductSet`, `CombatSet` y `MoneySet` (`server_src/game/model/sets/`) existen pero están vacías, y nada las usa. La zona del centro comunitario sí existe en el mapa (`ZoneLayout`).

### General

- [ ] **Interacción para donar** items (y oro, para el set de dinero). Puede ser un comando de chat como con los comerciantes, o una acción nueva del protocolo.
- [ ] **Consultar el progreso** de cada set: qué falta y qué ya se donó.
- [ ] **Multijugador:** si un jugador completa un set, cuenta como completo para todos y todos reciben el premio. Cada ítem de un set cuenta como donado si al menos un jugador cumplió la condición.
- [ ] **Pantalla final** de felicitación al completar todos los sets (SDL).
- [ ] **Guardar el progreso** de los sets en el `.sav` (ver [Persistencia](#13-persistencia)).

### Los cinco sets

| Set | Requisito | Premio |
|---|---|---|
| Cultivos | 3 frutillas, 3 cebollas, 3 papas y 3 calabazas, todas de calidad **increíble o perfecta** | 5 semillas de cada cultivo |
| Metales | 10 carbón, 7 lapislázuli, 5 plata, 3 oro | 500 de oro |
| Productos animales | 5 leches, 10 huevos | 1 vaca y 2 gallinas; si ya está en el tope, el precio de compra de cada animal |
| Pelea | ver abajo | +25% de vida y energía máximas |
| Dinero | donar 10.000 de oro | al día siguiente, 50% de descuento al comprar y precio doble al vender |

**Set de pelea.** Requiere registrar las muertes de enemigos por jugador:

- [ ] 3 esqueletos, cada uno de una habitación (nivel) consecutiva distinta.
- [ ] 2 vampiros de la **misma pareja**.
- [ ] 4 orcos del **mismo grupo**.
- [ ] Sobrevivir a 1 calavera sin recibir daño de ningún enemigo en esa sala.

Para esto los enemigos tienen que saber a qué pareja o grupo pertenecen (hoy `LevelSpawner` los crea, pero no guarda un id de grupo).

Notas de implementación:

- El set de cultivos ahora es alcanzable: la calidad ya existe (`[crop_quality]` en el TOML). Con la configuración actual, regar a primera hora y cosechar apenas madura da increíble o perfecta.
- El premio del set de animales puede reusar `AnimalFarm::buy`, que ya respeta los topes.
- El premio del set de pelea necesita que la vida y la energía máximas sean por jugador, no solo `initial_hp` / `initial_energy` del config.
- El premio del set de dinero necesita que los precios de compra y venta de los NPC acepten un multiplicador del día.

---

## 4. Mazmorra: enemigos y trampas

**Toca:** servidor (lógica) y SDL (sprites, proyectiles, trampas).

### Calaveras

- [x] No se pueden matar (`Skull::is_killable` devuelve `false`) y no hacen daño cuerpo a cuerpo.
- [ ] **Lanzan llamas a distancia.** No hay proyectiles en el servidor.
  - Azules: básicas.
  - Verdes: el doble de daño que las azules, a la mitad de velocidad.
- [ ] **Solo una por cuarto.** Revisar el spawner.
- Los sonidos `flameSpell.wav` y `flameSpellHit.wav` ya están en `assets/sfx/`.

### Vampiros

- [x] Pareja vampira + vampiro, con frenesí cuando muere uno (`vampire_female`, `vampire_male`, config en `[enemies]`).
- [~] **Revivir.** El enunciado pide que revivan después de unos segundos **solo si cae sangre**: un jugador muere o queda gravemente herido cerca. Hoy `Vampire::can_revive()` devuelve siempre `true`; falta la condición de la sangre (y dibujar la sangre en SDL).

### Orcos

- [?] Grupos de 3 a 6. Revisar el spawner.
- [x] 20% de soltar plata al morir (`orc_silver_drop_chance`).
- [ ] Manada que aparece al picar plata (10%). Depende de [Minería](#2-minería).

### Esqueletos

- [?] Aparecen solos y reviven pasado un tiempo. Revisar.

### Trampas

- [ ] **Pinches en el suelo** que se activan por tiempo.
- [ ] **Lanzallamas en las paredes** que se activan por tiempo.

Las dos hacen daño al jugador si lo agarran activas. Hacen falta como entidades nuevas en el protocolo y su posición en el mapa (o el editor).

### Oro

- [x] Todos los enemigos pueden soltar oro al morir (`gold_drop_chance`).
- [x] Cofres con oro en la mazmorra (`[chests]`, se renuevan cada día).

---

## 5. Granja: cultivos

**Toca:** servidor; el aviso de riego también toca protocolo y SDL.

Ya hecho: arar, plantar, regar, crecer en 3 etapas, resecarse sin riego y calidad al cosechar (ver [Ya hecho](#ya-hecho-referencia)).

- [ ] **Riegos por día según el cultivo.** Hoy todos se riegan una vez por día.

  | Cultivo | Riegos por día | Días hasta cosecha |
  |---|---|---|
  | Frutilla | 2 | 4 |
  | Cebolla de verdeo | 3 | 2 |
  | Papa | 2 (tolera saltear alguno) | 3 |
  | Calabaza | 1 | 7 |

  Implica que `Crop` sepa cuántos riegos le faltan hoy y desde qué hora necesita el próximo. El puntaje de riego de la calidad (`Crop::harvest_quality`) ya mide el retraso en minutos, así que se adapta a varios riegos.
- [ ] **Avisar al jugador cuando un cultivo necesita agua.** El enunciado lo exige y hay íconos en los assets. Hoy el cliente no sabe si la tierra está regada, porque el `EntityDTO` del suelo no lo manda. Hay que mandarlo (otro estado o un campo) y que SDL dibuje el ícono.
- [ ] **Recosecha de la frutilla:** después de la primera cosecha rinde otra cada 2 días sin replantar. Hoy al cosechar la tierra queda vacía.
- [ ] **Calabaza en 7 días:** el TOML tiene `pumpkin_days = 6`; el enunciado dice 7.
- [ ] **SDL: dibujar el cultivo reseco** (`CROP_STATE_WITHERED = 3`). Hoy cae en el caso de "maduro" en `CameraRenderer::render_crop` y se ve listo para cosechar. La hoja de sprites no tiene planta seca: se puede teñir de marrón el sprite de crecimiento con `SetColorMod`, y resetear el color después porque la textura es compartida.
- [?] **SDL: íconos de calidad.** `TextureManager::get_item_texture` ya elige la columna del fruto según la calidad. Hasta ahora todo salía base; revisar a ojo que coincida con el mensaje "Cosechaste X (calidad)".
- [ ] **Opcional:** con el inventario lleno, el cultivo no se cosecha y la suerte se vuelve a tirar en el próximo intento. Se puede evitar tirando la suerte al plantar y guardándola.

---

## 6. Granja: animales

**Toca:** servidor y SDL.

Ya hecho: comprar y vender con Marnie, topes de 5 vacas y 10 gallinas, deambular por la granja, vaca lista cada 2 días con aviso por chat, ordeñar con Espacio, gallina que pone un huevo por día en el piso, guardado.

- [?] **SDL: dibujar vacas y gallinas.** El servidor las manda como `ENTITY_TYPE_ANIMAL` (`kind` 0 vaca, 1 gallina; `state` 1 = vaca lista). Revisar que se vean, se animen y muestren cuándo se pueden ordeñar.
- [ ] **Calidad de leche y huevos.** Hoy siempre salen base. El enunciado pone la calidad dentro de "Cultivos" pero dice "cada producto": decidir con el corrector si aplica.

---

## 7. Decoración y Robin

**Toca:** servidor (catálogo, colocar muebles, guardado) y SDL (sprites, colocación).

Hoy el único mueble es la cama, y Robin vende solo cama y cofre (`[shop.robin]`, `offers_per_day = 1`).

- [ ] **Catálogo de muebles y decoración.** El enunciado pide que Robin alterne **7 productos por día**.
- [ ] **Los muebles comprados aparecen en el inventario** y se pueden **colocar en la granja o la cabaña** desde el juego. El cofre ya sigue este flujo (`GameWorld::place_chest`) y sirve de modelo.
- [ ] **Guardar los muebles colocados** en el `.sav`.
- [ ] Los muebles colocados tendrían que respetar las colisiones (ver [Mapa](#1-mapa-puertas-escaleras-y-colisiones)).

---

## 8. Regalos

**Toca:** servidor, protocolo y SDL.

No existe.

- [ ] El jugador selecciona un item del inventario, se acerca a otro jugador y le hace click.
- [ ] El receptor elige **aceptar o rechazar**.
- [ ] Si acepta, el item pasa de un inventario al otro. Si al receptor no le entra, se cancela o se devuelve.
- [ ] **No se pueden regalar herramientas ni la cama** (ya existe `is_starter_item`).

---

## 9. Chat y comerciantes

**Toca:** servidor y SDL.

- [x] Mensajes públicos (broadcast) y privados con `@usuario` (`ChatRouter`).
- [?] El privado solo tiene que llegar si el destinatario está conectado. Revisar.
- [x] Comandos `/consultar_catalogo`, `/comprar <producto> <cantidad>`, `/vender <producto> <cantidad>`, con mensaje de rechazo si no corresponde.
- [?] **Arrancar la interacción con click.** El enunciado pide acercarse al comerciante y hacerle click para que salude y diga sus comandos. Revisar cómo se arranca hoy.

---

## 10. Cliente: interfaz, mapa, sonido y configuración

**Toca:** SDL.

- [ ] **Mapa general.** Una vista con el mapa del juego, la posición del jugador y de todos los demás en tiempo real, y los puntos de interés (granja, mercado, centro comunitario, entrada a la mazmorra) bien visibles.
- [ ] **Música por zona.** Hoy solo existe `assets/music/menu.wav`. El enunciado recomienda música distinta para pueblo, granja y mazmorra.
- [~] **Efectos de sonido.** Hay riego, ordeñe, levantar items, cofres, golpes y pasos. Faltan, por ejemplo, cosechar (`harvest.wav` ya está en los assets), picar mineral (`discoverMineral.wav` ya está), llamas de las calaveras y comprar o vender (`coins.wav` ya está).
  - Ojo: el sonido de cosecha no puede comparar el mensaje exacto, porque ahora lleva la calidad: "Cosechaste cebolla (increible)". Usar el prefijo `"Cosechaste "`.
- [ ] **Configuración dentro del juego.** El menú (Escape) tiene volver al juego, hacer multiplayer, volver al lobby y salir. Faltan:
  - control de volumen de sonido;
  - control de volumen de música.

  El protocolo ya tiene `SOUND_CONTROL` y `MUSIC_CONTROL` en el dominio `SETTINGS`. El enunciado pide que los cambios se apliquen en tiempo de ejecución.
- [x] Botón "Código Multiplayer" en el menú.
- [x] Botón de salida del cliente.
- [?] **Cerrar el servidor con `q`** está (`QUIT_COMMAND`). Revisar que todos los clientes conectados se cierren solos cuando el servidor se cierra, y que cerrar un cliente no cierre el servidor.
- [?] **Energía y vida bajas.** Revisar que con energía al 10% o menos el jugador camine a la mitad de velocidad y que el cliente lo muestre. En el servidor están `EXHAUSTED_PERCENT = 10` y `BADLY_HURT_PERCENT = 20` (`player.cpp`), y con poca vida la espada hace la mitad de daño.
- [ ] **Vista del contenido de los cofres.** El servidor ya maneja abrir, guardar y sacar (`INTERACT/CHEST`). Falta la pantalla en SDL.
- [?] **Mapas creados con el editor.** Revisar que SDL dibuje bien cualquier mapa del editor, por ejemplo la granja del sur.

---

## 11. Lobby

**Toca:** lobby (Qt).

- [x] Partida nueva con customización del personaje y elección de mundo.
- [?] **Retomar partida.** Revisar que la lista muestre:
  - nombre de la partida;
  - nombre del personaje;
  - **imagen del personaje**;
  - si es multiplayer.

  Al hacer click se carga la partida, aunque el creador no esté conectado.
- [?] **Unirse con código.** Revisar que lleve a la customización del personaje sin poder elegir la granja.

---

## 12. Cheats

**Toca:** servidor y SDL (teclas o comandos).

Hoy: J resta 25 de vida, K resta energía, L suma oro.

- [ ] Vida en una cantidad X, incluidos valores muy altos (no solo restar 25).
- [ ] Energía en una cantidad X, incluidos valores muy altos.
- [~] Agregar o **quitar** oro: hoy solo se agrega.
- [ ] Completar un set específico del centro comunitario. Depende de [Centro comunitario](#3-centro-comunitario).
- [ ] Completar todos los sets.
- [ ] Pasar de nivel en la mazmorra automáticamente.
- [ ] Cuidar todos los cultivos automáticamente: regar todo lo plantado.
- [ ] Cuidar todos los animales automáticamente: dejar listas las vacas, juntar productos.

Sugerencia: hacerlos como comandos de chat (`/cheat vida 500`). Así aceptan cantidades y no ocupan teclas.

---

## 13. Persistencia

**Toca:** servidor.

- [x] Guardado automático al terminar el día, un archivo por partida (`saves/<codigo>.sav`), reescrito entero.
- [x] Las secciones nuevas se agregan **al final** del archivo y se leen con un chequeo `peek()`. Así los saves viejos siguen cargando. Orden actual: tiles, loot, cofres, animales, sequía de cultivos, datos de calidad.
- [ ] Agregar con el mismo criterio lo que falte guardar:
  - progreso del centro comunitario;
  - muebles colocados;
  - piedras picadas, si se decide guardarlas;
  - vida y energía máximas por jugador (premio del set de pelea).

---

## 14. Entregables y requisitos técnicos

**Toca:** todo el equipo.

### Instalador

- [ ] Script (shell, Makefile o CMake) que:
  - [ ] descarga e instala las dependencias (SDL2, SDL2pp, Qt, toml++, gtest…);
  - [ ] compila el proyecto;
  - [ ] corre los tests unitarios;
  - [ ] copia los binarios a `~/.local/bin`;
  - [ ] copia los assets a `~/.local/share/NAME/`;
  - [ ] copia la configuración a `~/.config/NAME/`.
- [ ] **Rutas en el código.** Hoy se usan rutas relativas al directorio de ejecución (`assets/...`, `config/server.toml`, `maps/`, `saves/`). Instalado, el juego tiene que encontrar los assets en `~/.local/share/NAME/` y la config en `~/.config/NAME/`. Conviene centralizar las rutas en un solo lugar, con estas como respaldo si no existen las de desarrollo.
- [ ] Definir `NAME` (el nombre del TP).

### Documentación

- [ ] Manual del usuario.
- [ ] Documentación técnica.
- [ ] Manual de proyecto.

### Otros

- [ ] **Video promocional** que muestre todos los features, incluido el editor, orientado a "vender" el juego.
- [~] **Tests del protocolo con GoogleTest** (requisito). Hay tests (`tests/session_admin_test.cpp`, `tests/chest_test.cpp`):
  - [ ] Resolver `vampire_test.cpp`: está comentado en `tests/CMakeLists.txt` porque el archivo no está en el repo.
  - [ ] Cubrir los mensajes nuevos: entidades de animales (con `kind`), estados de cultivo (incluido el reseco), cofres de guardado, y lo que se agregue (minería, sets, regalos).
- [?] **Compila en Ubuntu 24.04** (o Xubuntu 24.04). Probarlo en una instalación limpia antes de entregar, idealmente con el instalador.
- [x] C++20, sockets bloqueantes, protocolo propio, configuración en TOML.
- [?] **Valores mínimos en el TOML.** El enunciado pide parametrizar velocidad del día, precios de compra y venta de todo, vida y energía iniciales, máximo de jugadores, vida y daño de cada enemigo, y daño del arma. Revisar que todos estén en `config/server.toml`; a primera vista sí.

---

## Ya hecho (referencia)

Para no repetir trabajo, lo que ya está implementado en el servidor:

- **Día:** de 6 a 2 hs, velocidad configurable, dormir en la cama, desmayo por energía o vida, despertar con la mitad de vida y energía si no se durmió, el día termina cuando todos están dormidos o desmayados.
- **Inventario:** 9 slots, se apila por tipo **y calidad** hasta 50.
- **Cofres de guardado:** 30 slots, se compran a Robin, se colocan en la granja, guardar y sacar items, persistencia.
- **Cultivos:**
  - arar, plantar, regar y crecer en 3 etapas (brote, intermedio, maduro);
  - se resecan tras `dry_days_to_wither` días seguidos sin riego, con aviso por chat;
  - calidad al cosechar: rapidez del riego, rapidez de la cosecha y suerte; todo en `[crop_quality]`;
  - multiplicadores de precio en `[prices] quality_multipliers`.
- **Animales:** ver [Granja: animales](#6-granja-animales).
- **Enemigos:**
  - deambulan y persiguen al jugador;
  - esqueletos, orcos, vampiros con frenesí y calaveras;
  - sueltan oro y los orcos plata;
  - la espada cuesta vida.
- **Cofres de oro** en la mazmorra.
- **Comerciantes:** Marnie, Clint, Pierre y Robin, con catálogo diario y compra y venta por chat.
- **Chat** público y privado.
- **Multijugador** con código y guardado por partida.
- **Mapas del editor:** el servidor los carga (`WorldMap`, `ZoneLayout`).
