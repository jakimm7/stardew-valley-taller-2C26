# Documentación técnica: lobby y editor (Qt)

Este documento describe las dos partes del proyecto hechas con Qt: el **lobby** del cliente y el **editor de mapas**. Explica cómo están organizadas, cómo se comunican sus piezas y por qué se tomaron las decisiones principales. Las rutas son relativas a `stardew/`.

## Índice

1. [Qt en el proyecto](#1-qt-en-el-proyecto)
2. [Lobby](#2-lobby)
3. [Editor de mapas](#3-editor-de-mapas)
4. [Decisiones de diseño](#4-decisiones-de-diseño)

---

## 1. Qt en el proyecto

Qt Widgets se usa en dos ejecutables:

| Ejecutable | Dónde | Para qué |
|---|---|---|
| `taller_cliente` | `client_src/lobby/`, `client_src/client.cpp` | Pantallas previas a la partida: conexión, crear, unirse, cargar y elegir el personaje. |
| `taller_editor` | `editor/` | Crear y editar los mapas (`maps/*.toml`) que usa el servidor. |

Los dos usan los mismos mecanismos de Qt:

- **Loop de eventos:** `QApplication::exec()` despacha clicks, teclas, timers y repintados. El código propio siempre corre como reacción a un evento.
- **Señales y slots:** los widgets avisan lo que pasó (`clicked`, `toggled`, `currentRowChanged`…) y `connect` lo une a un método o a una lambda. Las clases con señales llevan `Q_OBJECT`, y el moc se activa con `AUTOMOC ON` en CMake.
- **Árbol de `QObject`:** cada widget es hijo de otro (por constructor o por layout), y el padre destruye a sus hijos. Por eso los widgets se crean con `new` y no se liberan a mano.
- **Layouts:** `QHBoxLayout`, `QVBoxLayout` y `QGridLayout` acomodan los widgets; no hay posiciones fijas.
- **Widgets propios:** cuando hace falta dibujar a mano, se hereda de `QWidget` y se redefinen `paintEvent` y los eventos del mouse (`MapCanvas`, `MenuBackground`).

Los dos ejecutables usan el modelo de `common_src` (`WorldMap`, `Zone`, `WorldMapIO`, `TileCatalog`, `MapValidator`), que **no depende de Qt**: lo comparten con el servidor y con el juego en SDL.

---

## 2. Lobby

### 2.1 Vista general

```
Client (client.cpp) ── dueño del QApplication; alterna lobby (Qt) ↔ juego (SDL)
 ├─ lobby_backend   ── conexión y pedidos al servidor (sin Qt)
 └─ lobby_window    ── interfaz (sin sockets)
      ├─ MenuBackground              fondo animado (central widget)
      ├─ QStackedWidget              páginas: conexión, menú, crear/unirse, código, cargar
      ├─ CharacterCustomizerWidget   selector de personaje
      └─ LobbyAmbience               sonido ambiente (SDL_mixer)
```

### 2.2 Clases

| Clase | Archivo | Responsabilidad |
|---|---|---|
| `Client` | `client_src/client.cpp` | Corre el lobby; cuando el jugador entra a una partida, le pasa la conexión y el mapa a `Game`. Al volver del juego, reabre el lobby con la misma conexión. |
| `lobby_window` | `lobby/lobby_window.cpp` | Ventana y navegación entre páginas. Solo interfaz: le pide todo al backend. |
| `lobby_backend` | `lobby/lobby_backend.cpp` | Dueño del `ClientProtocol`. Arma los `OperationDTO`, espera la respuesta y parsea el mapa recibido. |
| `CharacterCustomizerWidget` | `lobby/character_customizer_widget.cpp` | Flechas por capa (cuerpo, pantalón, remera, accesorio, pelo, sombrero) y vista previa. |
| `SkinRender` | `lobby/skin_render.cpp` | Dibuja el personaje apilando capas con `QPainter`. Lo usan el selector y la tabla de partidas. |
| `LobbyTheme` | `lobby/lobby_theme.cpp` | Hoja de estilos (QSS) y paleta de la aplicación. |
| `MenuBackground` | `lobby/menu_background.cpp` | Fondo en capas con nubes y pájaros animados (`QTimer` + `paintEvent`). |
| `LobbyAmbience` | `lobby/lobby_ambience.cpp` | Sonido de pájaros con SDL_mixer mientras el lobby está abierto. |

Los ids del personaje salen de `common_src/skin_catalog.h`, el mismo catálogo que usa el juego. El personaje se ve igual en el lobby y en la partida.

### 2.3 Navegación

Las cinco páginas se crean una sola vez y viven en un `QStackedWidget`. `showPage` cambia la página visible y ajusta el panel. La página de "crear partida" también sirve para "unirse": `openRoomSetup` oculta el nombre y el mapa y cambia el texto del botón.

### 2.4 Señales

- Cada botón conecta `clicked` con una lambda que valida los campos y llama al backend.
- Cuando el servidor confirma la entrada, la ventana emite su **señal propia** `gameStarted(player_id)`. `Client` la escucha, cierra la ventana y `exec()` termina. Así la ventana no conoce a `Game` ni a SDL.

### 2.5 Comunicación con el servidor

- **Pedido → respuesta, en el hilo de Qt.** `lobby_backend::send_request` manda la operación y espera una única respuesta de la misma acción. En el lobby no hay hilos extra (ver `protocolo_e_hilos.md`).
- **El mapa llega como texto.** Las respuestas de crear, unirse y cargar traen el TOML del mapa. `to_join_results` lo parsea con `WorldMapIO::load_from_string`, el mismo código que usa el editor.
- **Errores de red.** Toda acción que habla con el servidor pasa por `runGuarded`. Si se pierde la conexión, se muestra el error y se vuelve a la página de conexión. El backend se desconecta solo ante cualquier falla, así la conexión nunca queda a medias.

### 2.6 Del lobby al juego

```
Client::run
  lobby_window.show() → qt_app.exec()          ← corre el lobby
     ... crear / unirse / cargar → emit gameStarted → close()
  exec() termina
  releaseProtocol() + takeWorldMap()           ← la conexión y el mapa salen del backend (move)
  Game(player_id, protocol, map).execute()     ← corre SDL
  si el juego vuelve al lobby → se repite con la misma conexión (resumeSession)
```

---

## 3. Editor de mapas

### 3.1 Vista general

```
main ── TileCatalog::load(tiles.toml) ── EditorWindow
                                          ├─ panel: zonas, música, tamaño, modo, paleta, abrir/guardar
                                          └─ QScrollArea → MapCanvas (dibuja la zona y recibe el mouse)

                        al guardar: MapValidator → CollisionCalculator → WarpGenerator → WorldMapIO::save
                        al abrir:   WorldMapIO::load → FootprintSync → MapValidator
```

### 3.2 Clases

| Clase | Archivo | Responsabilidad |
|---|---|---|
| `EditorWindow` | `editor/editor_window.cpp` | Dueña del catálogo y del `WorldMap`. Arma la interfaz, filtra la paleta, cambia de zona, guarda y abre. |
| `MapCanvas` | `editor/map_canvas.cpp` | Dibuja la zona activa y traduce clicks y arrastres en llamadas a `Zone` (`set_ground`, `set_object`, `place_entity`, `set_spawn`, `clear_cell`). |
| `SpriteLoader` | `editor/sprite_loader.cpp` | Carga las hojas de sprites una vez y recorta, espeja y recolorea los sprites que indica el catálogo. |
| `WorldTemplate` | `editor/world_template.cpp` | Mundo inicial con todas las zonas obligatorias: granja, pueblo, interiores y las minas. |
| `WarpGenerator` | `editor/warp_generator.cpp` | Crea todos los warps a partir de dónde están los edificios y portales. |
| `FootprintSync` | `editor/footprint_sync.cpp` | Al abrir un mapa viejo, ajusta el tamaño de las entidades al del catálogo actual. |

Del lado de `common_src`, el editor usa `TileCatalog` (qué se puede poner), `Zone` y `WorldMap` (el modelo y sus invariantes), `CollisionCalculator`, `MapValidator` (reglas del juego) y `WorldMapIO` (TOML).

### 3.3 Flujo de edición

1. **Al arrancar**, `buildPixmaps` recorta todos los sprites del catálogo y los registra en el canvas por id o por tipo.
2. **Elegir el modo** (suelo, objetos, entidad, spawn, borrar) llama a `refreshPalette`. La paleta muestra solo lo de esa capa y lo permitido en el tipo de zona actual (`allowed_in`). Cada ítem guarda su tipo y su id en `Qt::UserRole`.
3. **Elegir un ítem** le indica al canvas qué tile o entidad se va a colocar.
4. **Hacer click o arrastrar** llama a `applyToolAt`, que pasa el píxel a celda y llama al setter de `Zone`. `Zone` valida (límites, superposición). Después `update()` hace que Qt llame a `paintEvent`, que redibuja la zona desde el modelo.

Con el click derecho se borra: el primer borrado saca el objeto o la entidad, y el segundo vuelve el suelo al suelo por defecto.

### 3.4 Guardar y abrir

| Acción | Pasos | Si falla |
|---|---|---|
| **Guardar** | `validate_rules` → colisión → `WarpGenerator` → `validate_with_catalog` → `WorldMapIO::save` (archivo `.tmp` + `rename`) | Muestra todos los errores juntos y no guarda. |
| **Abrir** | `WorldMapIO::load` → `FootprintSync` → `validate_with_catalog` | Si el archivo está roto, no abre. Si solo rompe reglas, abre y avisa, para poder arreglarlo. |

### 3.5 Lo que el editor calcula solo

- **Colisión:** sale del catálogo (tiles caminables y área sólida de cada entidad) y se guarda en el mapa. El servidor la usa sin necesitar el catálogo.
- **Warps:** el usuario coloca edificios y portales (`cabin`, `to_town`, `mine_entrance`, escaleras…). `WarpGenerator` sabe qué tipo conecta con cuál, toma la puerta del catálogo (`door_x`, `door_w`, `door_up`) y ubica la llegada en una celda caminable.
- **Spawn:** al colocar la cabaña, el spawn queda delante de su puerta. Solo se edita en la zona inicial, que es la que usa el servidor.
- **Bordes y alambrados:** el mapa guarda solo ids. Los bordes entre suelos (autotiles) y la pieza de cada alambrado se eligen al dibujar, según los vecinos.

---

## 4. Decisiones de diseño

### Generales

- **Un solo modelo para todos:** editor, servidor y cliente leen y escriben el mapa con las mismas clases de `common_src`. Lo que el editor guarda es exactamente lo que el servidor carga y lo que el cliente recibe.
- **El modelo no depende de Qt:** `Zone`, `WorldMap` y el resto usan `std::string` y `std::vector`. La conversión a `QString` y `QPixmap` se hace solo en las clases de interfaz.
- **El modelo cuida sus invariantes:** las ventanas no validan coordenadas ni superposiciones; llaman a los setters de `Zone`, que lanzan una excepción si algo es inválido.
- **Qt y SDL nunca corren a la vez:** primero termina el loop de Qt y recién después empieza el de SDL. La conexión pasa de uno al otro moviendo un `unique_ptr`, así siempre tiene un solo dueño.

### Lobby

- **Vista separada de la conexión:** `lobby_window` no conoce sockets y `lobby_backend` no conoce Qt. Se puede cambiar la interfaz sin tocar la red, y al revés.
- **Sin hilos en el lobby:** es pedido y respuesta con mensajes chicos. Un socket bloqueante en el hilo de Qt alcanza y evita colas y sincronización.
- **Señal propia para entrar al juego:** `gameStarted` desacopla la ventana de `Client` y de `Game`.
- **Reutilizar la conexión al volver del juego:** el backend se construye con el protocolo ya abierto, y `resumeSession` salta directo al menú.
- **Las excepciones no salen de los slots:** `runGuarded` las atrapa, porque Qt no admite que una excepción escape de un slot hacia su loop.
- **Estética por hoja de estilos:** los bordes de madera usan `border-image` (9-slice), que estira el centro y mantiene las esquinas. Así un mismo `.png` sirve para cualquier tamaño de botón o panel. Los textos de los botones son imágenes con la tipografía del juego.
- **Audio con SDL_mixer:** ya era una dependencia del juego. Se libera antes de emitir `gameStarted` para que el juego pueda abrir el dispositivo de audio.

### Editor

- **La lógica no está en el canvas:** `MapCanvas` traduce eventos a llamadas del modelo. Las reglas están en `Zone` (por celda) y en `MapValidator` (del mundo entero).
- **Dos niveles de validación:** `Zone` valida en cada click; `MapValidator` valida al guardar y al abrir, porque reglas como "están todas las minas" o "la llegada del warp es caminable" solo tienen sentido con el mundo completo. El validador devuelve todos los errores juntos para corregirlos de una vez.
- **Lo derivado no se edita a mano:** colisión y warps se calculan al guardar a partir de las entidades y del catálogo. No pueden quedar desincronizados con lo que se ve.
- **El catálogo manda:** qué existe, en qué zonas se permite, su tamaño, su colisión y su puerta salen de `assets/tiles.toml`. Agregar un asset no requiere tocar código.
- **Mundo base completo:** `WorldTemplate` crea todas las zonas obligatorias, así un mapa nuevo ya tiene la estructura que el juego necesita.
- **Sprites recortados una sola vez:** `buildPixmaps` prepara todas las imágenes al inicio. `paintEvent`, que se llama muy seguido, solo busca y dibuja.
- **Dibujo por capas y por profundidad:** suelo, objetos, entidades ordenadas por su base (`stable_sort`, así lo de más abajo queda delante sin parpadeos entre empates), y encima la colisión, los warps, el spawn y el hover.
- **Guardado atómico:** se escribe a un `.tmp` y se renombra. Un error a mitad de escritura no deja un mapa corrupto.
- **Abrir mapas con problemas:** si el archivo se puede leer pero rompe reglas, el editor lo abre igual y avisa, para poder arreglarlo en lugar de perderlo.
