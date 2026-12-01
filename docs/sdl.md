# Cliente SDL, comunicación y renderizado

Este documento describe la implementación actual del juego y complementa [protocolo e hilos](protocolo_e_hilos.md). El objetivo es distinguir las decisiones del servidor de la representación que construye el cliente.

## Índice

1. [Vista general](#1-vista-general)
2. [Qué significa que el cliente sea dummy](#2-qué-significa-que-el-cliente-sea-dummy)
3. [`GameState`: copia para presentación](#3-gamestate-copia-para-presentación)
4. [Golpe y retroceso de un enemigo](#4-golpe-y-retroceso-de-un-enemigo)
5. [Animaciones](#5-animaciones)
6. [Constant frame rate en `Game.cpp`](#6-constant-frame-rate-en-gamecpp)
7. [Caché de renderizado de zonas](#7-caché-de-renderizado-de-zonas)
8. [Audio SDL: efectos, música y configuración](#8-audio-sdl-efectos-música-y-configuración)
9. [Uso de IA](#5-uso-de-ia)

---

## 1. Vista general

El cliente tiene un lobby Qt y una etapa de juego SDL. Al entrar a una partida, `Client::run` obtiene el protocolo y el mapa descargado desde el lobby, construye `Game` y ejecuta el juego. El mapa es una copia local utilizada, entre otras cosas, para dibujar las zonas; el servidor conserva su propio modelo del mundo. Ver [client.cpp](../stardew/client_src/client.cpp) y [game.cpp](../stardew/sdl_src/sdl_wrappers/game.cpp).

```text
Jugador -> eventos SDL -> InputHandler -> cola outgoing -> ClientSender
    -> protocolo binario sobre TCP -> receiver del servidor -> cola de la partida
    -> GameLoop -> GameWorld y reglas -> respuestas por zona o jugador
    -> ClientReceiver -> cola incoming -> OutputHandler -> GameState
    -> CameraRenderer y demás renderers -> ventana SDL
```

SDL se ocupa de entrada, ventana, audio y gráficos: no se comunica directamente con el servidor. La comunicación usa `ClientProtocol`, sockets TCP y DTOs; el sender y el receiver corren en hilos separados mientras el hilo principal procesa eventos y renderiza. En cada cuadro, `OutputHandler::process_messages` vacía la cola disponible con `try_pop`, sin esperar por la red. Una cola de recepción cerrada hace que termine el juego. Ver [client_sender.cpp](../stardew/client_src/network/client_sender.cpp), [client_receiver.cpp](../stardew/client_src/network/client_receiver.cpp) y [output_handler.cpp](../stardew/sdl_src/handlers/output_handler.cpp).

El servidor procesa los comandos en el `GameLoop` de la partida, el único que modifica su `GameWorld`. En la configuración actual funciona a 30 ticks por segundo, independiente del objetivo visual de 60 FPS del cliente. El servidor envía respuestas dirigidas a un jugador, actualizaciones a quienes están en una zona y snapshots completos cuando corresponde. Ver [game_loop.cpp](../stardew/server_src/game/game_loop.cpp) y [server.toml](../stardew/config/server.toml).

### SDL y los hilos del cliente

**SDL utiliza el hilo principal del cliente para la ventana, los eventos y el renderizado.** En el código del juego no se crea un hilo propio para dibujar ni un hilo por animación: `Client::run` llama a `Game::execute` y ese mismo hilo ejecuta el ciclo de cuadros. Allí se llama, en orden, a `InputHandler::poll_events`, `OutputHandler::process_messages`, `render_game`, `SoundPlayer::update` y `cfr`. La espera de `cfr` duerme ese hilo, no crea uno nuevo.

Durante la partida, `Game::execute` también inicia dos hilos de red del proyecto. Ambos heredan de `Thread`, cuyo `start` crea un `std::thread`; no son hilos de renderizado de SDL:

| Hilo             | Responsabilidad                                                                                                   |
| ---------------- | ----------------------------------------------------------------------------------------------------------------- |
| Principal        | Procesa eventos SDL, encola pedidos, aplica respuestas a `GameState`, dibuja y solicita la reproducción de audio. |
| `ClientSender`   | Espera operaciones en `outgoing` y las envía mediante el protocolo.                                               |
| `ClientReceiver` | Espera respuestas del socket y las deposita en `incoming`. No modifica `GameState` ni renderiza.                  |

Las colas son el punto de comunicación entre el hilo principal y los hilos de red. Por ejemplo, al presionar una tecla, el hilo principal pone un `OperationDTO` en `outgoing`; el sender lo transmite. En el sentido inverso, el receiver pone la respuesta en `incoming` y el hilo principal la consume en un cuadro posterior. Así, la recepción bloqueante no detiene directamente el ciclo SDL. Al salir, `Game::close_everything` coordina el cierre y hace `join` de ambos hilos. Ver [game.cpp](../stardew/sdl_src/sdl_wrappers/game.cpp), [thread.h](../stardew/common_src/thread.h), [client_sender.cpp](../stardew/client_src/network/client_sender.cpp) y [client_receiver.cpp](../stardew/client_src/network/client_receiver.cpp).

Esto describe los hilos **creados y gestionados explícitamente por el proyecto durante la partida**, no necesariamente todos los hilos del proceso. SDL, SDL_mixer, los controladores gráficos o de audio y otras bibliotecas pueden usar hilos internos según el backend y el sistema. Por ejemplo, `SoundManager` utiliza un mixer que abre el dispositivo de audio: el hilo principal solicita sonidos, pero no se debe concluir que toda la reproducción de audio ocurra en él ni atribuir esos posibles hilos internos al sender o al receiver. Su cantidad y comportamiento dependen de la implementación y del entorno. Ver [sound_manager.cpp](../stardew/sdl_src/audio/sound_manager.cpp) y [Mixer.cc](../stardew/libSDL2pp/SDL2pp/Mixer.cc).

## 2. Qué significa que el cliente sea dummy

En este proyecto significa que **la autoridad sobre las reglas y el estado compartido está principalmente en el servidor**, no que el cliente carezca de lógica. El cliente traduce entradas a pedidos, mantiene una copia para mostrar y calcula efectos visuales; no debería decidir por sí solo si un movimiento, daño o intercambio ocurrió en el mundo.

### Evidencia en el código

- **Movimiento:** `InputHandler::sync_movement` envía una dirección o `STOP` cuando cambia la intención. No envía una posición calculada para reemplazar la del servidor. `GameLoop::step_player` llama a `GameWorld::move_player`, que calcula el paso y comprueba límites y colisiones. Luego envía la posición resultante al jugador y una actualización a los demás en la zona. `OutputHandler` aplica la posición recibida. Ver [input_handler.cpp](../stardew/sdl_src/handlers/input_handler.cpp), [game_loop.cpp](../stardew/server_src/game/game_loop.cpp) y [game_world.cpp](../stardew/server_src/game/game_world.cpp).
- **Uso de objetos y combate:** el cliente solicita usar un slot del inventario con `INTERACT/INVENTORY/OBJECT`. El servidor consulta el inventario real, determina qué objeto contiene el slot y ejecuta la acción. En el caso de la espada, la mina decide el alcance, el daño y el retroceso. El cliente muestra las respuestas y entidades recibidas; no envía cuánto daño aplicar. Ver [game_world.cpp](../stardew/server_src/game/game_world.cpp) y [mine.cpp](../stardew/server_src/game/mine.cpp).
- **Recoger objetos:** el cliente elige localmente el loot más cercano y manda su identificador, pero `GameWorld::pick_up_loot` comprueba en el servidor si existe y está al alcance antes de entregarlo. La elección local no demuestra por sí sola que la operación sea válida.
- **Actualizaciones:** el servidor genera `MAP` con el snapshot de entidades de la zona y también `SERVER_IMPULSE/ENTITY_UPDATE` con entidades modificadas. El cliente los transforma en datos de presentación. Ver [game_loop.cpp](../stardew/server_src/game/game_loop.cpp) y [output_handler.cpp](../stardew/sdl_src/handlers/output_handler.cpp).

### Cómo comprobarlo manualmente

1. Con dos clientes en la misma zona, mover un jugador contra un obstáculo: la posición que ven ambos debe respetar la colisión del servidor. La tecla por sí sola no cambia la posición autoritativa.
2. Intentar usar la espada sin un enemigo válido al alcance: el servidor devuelve error; no debe descontarse vida a un enemigo lejano ni producirse un golpe exitoso.
3. Golpear un enemigo sobreviviente con ambos clientes mirando: los dos deben recibir y dibujar la nueva posición decidida por el servidor. La animación puede verse en momentos ligeramente distintos por la red y los relojes locales.
4. Para una prueba más fuerte, enviar con un cliente de prueba un identificador de loot que existe pero está fuera de alcance: el servidor debe rechazarlo. Esto prueba la validación del servidor, no solamente las restricciones de la interfaz normal.

Estas pruebas son propuestas de verificación, no resultados de una ejecución realizada para este documento. No prueban exhaustivamente que todos los mensajes o reglas sean resistentes a un cliente modificado.

Como evidencia automatizada más acotada, [knockback_test.cpp](../stardew/tests/knockback_test.cpp) prueba directamente el modelo del servidor: dirección, distancia diagonal, detención ante una baldosa ocupada, duración del aturdimiento y compatibilidad por tipo de enemigo. Se pueden ejecutar con `./stardew/build/taller_tests --gtest_filter='Knockback.*'` desde la raíz, después de compilar el target `taller_tests`. Son pruebas unitarias: no verifican la transmisión por TCP, `GameState` ni lo que SDL muestra en pantalla.

### Límites y excepciones

- El cliente **sí toma decisiones locales de presentación e interacción**: selección de slot, menús, texto del chat, objetivo de clic, loot más cercano, cámara, cuadros de animación, audio y configuración audiovisual. Algunas condiciones también impiden enviar entradas, por ejemplo al abrir un menú o estar inconsciente. Son filtros de interfaz, no sustituyen una validación del servidor. Ver [input_handler.cpp](../stardew/sdl_src/handlers/input_handler.cpp).
- La animación de caminar se infiere de cambios de posición, y los tiempos de animación se calculan localmente con `steady_clock`. No hay un cuadro de sprite autoritativo enviado por el servidor ni garantía de sincronización exacta entre clientes.
- La animación de herramienta del jugador local se inicia al recibir una respuesta `INVENTORY` con `STATUS_OK`, sin comprobar que el resultado sea específicamente un espadazo. El renderer solo dibuja el movimiento si el slot seleccionado en ese momento contiene espada, pico o pala. Para otros jugadores se usa el contador `tool_uses` de la entidad. Por eso es un indicador visual, no una prueba independiente de que un golpe acertó.
- El cliente envía ciertas coordenadas o identificadores para interacciones, por ejemplo al colocar muebles. En ese caso no se puede afirmar que mande únicamente direcciones: el servidor debe comprobar el pedido. `GameWorld::move_decoration`, por ejemplo, comprueba zona y ubicación mediante `check_furniture_spot`.
- Existen comandos del dominio `CHEAT`, procesados por el servidor; por lo tanto, cliente dummy no equivale automáticamente a sistema antitrampas ni prueba que todos los comandos estén restringidos para un entorno hostil. La seguridad completa requiere revisar por separado todos los manejadores y permisos.

## 3. GameState: copia para presentación

`GameState` pertenece a `Game` en el cliente y es compartido por los handlers, renderers y reproductor de sonido. Guarda el último estado conocido y también datos puramente locales; no es el `GameWorld` autoritativo del servidor. El receiver solo deposita DTOs en `incoming`: el hilo principal los aplica a `GameState` antes de renderizar, por lo que no hay acceso concurrente directo desde el receiver a esta clase. Esto se penso para poder tener un comunicador entre el cliente y el servidor, sin consultar directamente con clases mas abstractas y aprovechar su uso para renderizado, audio y demás. Ver [game_state.h](../stardew/sdl_src/sdl_wrappers/game_state.h), [game_state.cpp](../stardew/sdl_src/sdl_wrappers/game_state.cpp) y [game.cpp](../stardew/sdl_src/sdl_wrappers/game.cpp).

Entre sus datos están:

| Datos                                                              | Procedencia o función                                                                                                        |
| ------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------- |
| `entities`                                                         | Entidades visibles convertidas de `EntityDTO` a `EntityRender`: posición, tipo, dirección, vida, estado, herramienta y skin. |
| `current_zone`, hora, inventario, loot y ubicaciones               | Información recibida del servidor para la zona o jugador. El loot de zona se reemplaza como lista completa.                  |
| Chat, diálogos, cofres, bundles y final de partida                 | Información recibida y estado de los paneles que se muestran.                                                                |
| Slot seleccionado, borrador del chat, scroll y paneles abiertos    | Estado local de interfaz.                                                                                                    |
| `moving_since`, `damaged_at`, `tool_swing_start` y flags de sonido | Tiempos y señales locales derivados de actualizaciones o de respuestas.                                                      |

Las entidades se guardan en un `unordered_map<int, EntityRender>`. Los jugadores usan su ID real; otros tipos usan offsets por tipo para que, por ejemplo, una cama y su dueño no compartan clave. El `EntityRender.id` conserva el ID original.

`OutputHandler` despacha por dominio y actualiza `GameState`:

1. `MAP`: fija la zona, reemplaza el conjunto de entidades con `update_world` y actualiza el inventario. Al reemplazarlo desaparecen las entidades que ya no están en el snapshot.
2. `MOVEMENT`: actualiza posición y dirección del jugador local.
3. `ENTITY_UPDATE`: `update_entities` agrega o reemplaza solo las entidades incluidas; conserva la skin previa cuando el mensaje incremental no la trae. También compara posiciones, vida y contador de usos para derivar señales visuales o de sonido.
4. Otros impulsos actualizan hora, estadísticas, inventario, loot, chat, avisos y paneles.

Los snapshots reconstruyen los `EntityRender`; conservan algunos tiempos anteriores, pero no `moving_since`. Por eso una animación de caminar inferida puede interrumpirse hasta el siguiente cambio de posición. Una actualización incremental no elimina por sí sola entidades ausentes: para eso se utiliza el snapshot completo.

## 4. Golpe y retroceso de un enemigo

### Del botón al estado del servidor

1. Con la espada seleccionada, el jugador presiona espacio. `InputHandler` encola el pedido de usar ese slot; `ClientSender` lo transmite.
2. `GameLoop::handle_interact` llama a `GameWorld::use_item`. Este comprueba que el slot exista y contenga un objeto y, para una herramienta, llama a `use_tool`.
3. `Mine::attack` busca enemigos matables en la misma zona y dentro de `sword_range`. `Enemy::is_near` compara la distancia por separado en X e Y: es un alcance rectangular por ejes, no un círculo ni un cono orientado según la dirección del jugador. El ataque puede afectar a más de un enemigo al alcance.
4. Se aplica daño; si el jugador está gravemente herido se usa la mitad del daño configurado, con división entera. Con la configuración actual son 15 puntos de daño normal, alcance 48 y costo de energía 2 en un ataque exitoso. Si no hay objetivo válido, se devuelve error.
5. Si el enemigo sobrevive y admite retroceso, `Enemy::knock_back` calcula el vector desde el centro del jugador hacia el centro del enemigo y lo normaliza. Si los centros coinciden, usa la dirección hacia abajo. Avanza en pasos de hasta un píxel por iteración, comprobando si la baldosa del centro del enemigo es transitable y no tiene roca; ante un obstáculo revierte el último paso y se detiene. El desplazamiento completo ocurre en el servidor durante la operación, no a lo largo de una animación cliente.
6. El enemigo queda aturdido la cantidad configurada de ticks. `Mine::update` omite su movimiento mientras `tick_stun` indique aturdimiento; este control no omite la posterior llamada general a `enemies_attack`, por lo que no debe describirse como una prohibición completa de atacar. La configuración actual pide 12 píxeles y 6 ticks, aproximadamente 0,2 segundos a 30 ticks por segundo.

Ver [game_world.cpp](../stardew/server_src/game/game_world.cpp), [mine.cpp](../stardew/server_src/game/mine.cpp), [enemy.cpp](../stardew/server_src/game/model/enemy.cpp) y [server.toml](../stardew/config/server.toml).

### Cómo llega a la pantalla

`take_damage` marca al enemigo como modificado; `set_position` también lo marca cuando cambia la posición redondeada. En la actualización del juego, `Mine::build_enemy_update` reúne los enemigos modificados en un `ENTITY_UPDATE`, y `GameLoop` lo envía a los jugadores de esa zona. `OutputHandler` llama a `GameState::update_entities`, que guarda la nueva posición y vida. `CameraRenderer::render_enemy` dibuja el sprite en esa posición menos el desplazamiento de la cámara.

Por lo tanto, **lo que se ve hacia atrás es la nueva posición real del servidor**. No hay interpolación de knockback en SDL: el sprite puede saltar directamente entre posiciones recibidas, según la frecuencia de actualizaciones y la red.

### Casos en que no se ve el retroceso

- La calavera no es matable y además declara que no admite knockback: la espada no la afecta en `Mine::attack`.
- Si el golpe mata al enemigo, no se llama a `knock_back`. El servidor lo retira de los enemigos activos; los vampiros pueden quedar como caídos para revivir. Se envía un snapshot cuando cambia la zona.
- Si hay pared, roca o borde no transitable en el camino, el desplazamiento se acorta o puede ser cero. Aun así se asignan los ticks de aturdimiento.
- Sin enemigo válido, fuera de la zona o alcance, el ataque no acierta. El alcance no depende de la dirección visual de la espada.
- Si varias actualizaciones llegan juntas o el cliente pierde cuadros, puede no apreciarse una transición suave; se renderiza la última posición procesada.

## 5. Animaciones

### Caminata del jugador

Cuando `update_entity_position` o `update_entities` detecta una posición distinta, guarda el instante en `moving_since`. `CameraRenderer::is_walking` considera que la entidad camina mientras el último cambio tenga como máximo 150 ms. El nombre del campo puede confundir: en la práctica se actualiza con **cada cambio de posición**, no solo cuando empieza a caminar. Si no llegan cambios a tiempo, vuelve al cuadro quieto.

`walk_frame_column` usa el tiempo monotónico local, con un cuadro cada 150 ms y la secuencia de columnas `0, 1, 0, 2`. `PlayerSprite` selecciona las filas por dirección, espeja varias capas para mirar a la izquierda y compone cuerpo, pantalón, remera, brazos, accesorio, pelo y sombrero. El cuerpo y pantalón cambian de columna; las capas superiores bajan un píxel en los pasos. La skin proviene del servidor, mientras la fase del ciclo se decide en cada cliente. Ver [camera_renderer.cpp](../stardew/sdl_src/renders/camera_renderer.cpp), [player_sprite.cpp](../stardew/sdl_src/renders/player_sprite.cpp) y [sdl_constants.h](../stardew/sdl_src/sdl_constants.h).

### Ataque y uso de herramientas del jugador

No se reproduce una hoja de cuadros de ataque del cuerpo. `render_tool_swing` dibuja la textura de la espada, el pico o la pala por separado, con una posición de mano y un ángulo base según la dirección. Durante 480 ms calcula `progreso = tiempo_transcurrido / 480 ms` y rota la herramienta con `ángulo_base - 70 * sin(progreso * pi)`, alrededor de un pivote cercano al mango. Después deja de dibujar ese movimiento.

Para el jugador local, `OutputHandler` inicia el reloj al recibir una respuesta exitosa de inventario y se dibuja el objeto del slot seleccionado en ese momento. Para otros jugadores, el servidor incrementa `tool_uses` y publica `held_tool` cuando el uso de una herramienta tiene éxito; `GameState` detecta un cambio de contador e inicia el reloj visual de esa entidad. El contador es de 8 bits y se compara por desigualdad, no es una cola de eventos: varias acciones entre actualizaciones pueden resumirse en una sola animación.

El swing local depende de la respuesta exitosa: un espadazo fallido no garantiza que se vea la animación. Como la selección se consulta al dibujar, cambiar de slot durante el swing puede cambiar o hacer desaparecer la herramienta mostrada. La regadera no está entre los tres objetos que dibuja `render_tool_swing`.

### Enemigos y otros elementos animados

Los enemigos no tienen en `render_enemy` una tira de ataque seleccionada por el ataque del servidor: su ataque cuerpo a cuerpo se resuelve en `Mine::enemies_attack`, mientras el cliente sigue mostrando reposo, movimiento o daño. La calavera dispara llamas que se representan como entidades con un parpadeo local. En estado `ENTITY_STATE_REVIVING`, el vampiro muestra el **último cuadro fijo** de su imagen de muerte, no una secuencia completa de muerte. Ver [camera_renderer.cpp](../stardew/sdl_src/renders/camera_renderer.cpp), [game_state.cpp](../stardew/sdl_src/sdl_wrappers/game_state.cpp) y [skull.cpp](../stardew/server_src/game/model/enemies/skull.cpp).

Las vacas y gallinas también usan `is_walking`: tienen cuatro cuadros de caminata de 160 ms y un cuadro quieto, con fila y espejo según el tipo y la dirección. Las trampas lanzallamas alternan imágenes localmente cuando su estado recibido es activo; las púas usan una imagen activa o inactiva. NPCs usan `render_pj`, que selecciona dirección pero no el ciclo de caminar del jugador.

## 6. Constant frame rate en `Game.cpp`

`Game::execute` inicia los hilos de red y calcula `rate = 1 / FRAMES_PER_SECOND`, actualmente 1/60 s, aproximadamente 16,67 ms. Usa `steady_clock`, adecuado para medir intervalos porque no depende de ajustes del reloj de pared. En cada iteración procesa entrada, cursor y mensajes; limpia y dibuja todos los renderers; presenta el cuadro; actualiza el sonido; y llama a `cfr`. Ver [game.cpp](../stardew/sdl_src/sdl_wrappers/game.cpp).

`cfr` compara el instante actual con `actual_time`, una referencia al inicio previsto del cuadro:

1. Calcula `elapsed = now - actual_time` y `rest = rate - elapsed`.
2. Si todavía queda tiempo, duerme `rest` y avanza la referencia un período. Por ejemplo, si el trabajo llevó 6 ms, intenta dormir aproximadamente 10,67 ms.
3. Si ya se pasó del plazo, calcula `behind = -rest` y `rest = rate - (behind % rate)`. Avanza la referencia por `behind + rest`, duerme hasta el siguiente límite de la grilla temporal y luego suma otro período para el cuadro siguiente. No ejecuta cuadros extra para recuperar los perdidos.

Es un **objetivo de cadencia**, no una garantía de 60 cuadros efectivos: renderizado costoso, planificación del sistema, carga de texturas o latencia pueden provocar cuadros perdidos. Además, el renderer se crea con `SDL_RENDERER_PRESENTVSYNC`, por lo que `Present` puede esperar la sincronización vertical según el backend; esa espera también cuenta dentro del tiempo del cuadro y puede interactuar con el limitador por sueño. El servidor tiene su propio reloj de ticks y, a diferencia del cliente, calcula ticks a avanzar cuando se atrasa.

## 7. Caché de renderizado de zonas

`CameraRenderer` mantiene `zone_backgrounds`, una textura por índice de zona usada bajo demanda. Al construirse consulta si el renderer soporta `SDL_RENDERER_TARGETTEXTURE` y los tamaños máximos de textura. Ver [camera_renderer.cpp](../stardew/sdl_src/renders/camera_renderer.cpp) y [camera_renderer.h](../stardew/sdl_src/renders/camera_renderer.h).

1. Al dibujar una zona, `zone_background` devuelve la textura existente si ya está cacheada.
2. Si no existe y el renderer soporta texturas destino, las dimensiones son positivas y entran en los límites informados, crea una textura del tamaño completo de la zona en píxeles.
3. Cambia el destino de SDL a esa textura y llama a `render_map` para dibujar suelo, autotiles, backdrop y objetos de la grilla. Luego restablece el destino y guarda la textura.
4. En los cuadros siguientes, `render_background` intersecta la cámara con los límites de la zona y copia solo el rectángulo visible de la textura a la pantalla.
5. Si no se puede cachear por soporte, tamaño o dimensiones, usa `render_map(zone, camera)` y dibuja las baldosas visibles en cada cuadro.

La caché evita recalcular y dibujar todos esos componentes estáticos del fondo en cada cuadro, a cambio de memoria para una textura completa por zona visitada. Promoviendo de esta manera, el uso de la memoria caché y bajando los niveles de consumo a la CPU para un mejor rendimiento.

No se cachea toda la escena: cultivos, entidades del mapa dibujadas aparte, muebles, loot, jugadores, enemigos, trampas y demás elementos se dibujan después. El renderer ordena entidades por la altura de sus pies y vuelve a dibujar ciertos elementos del mapa delante de personajes cuando corresponde. Tampoco hay que confundir esta caché de fondo compuesto con la caché de archivos y variantes recoloreadas que mantiene [texture_manager.cpp](../stardew/sdl_src/sdl_wrappers/texture_manager.cpp).

## 8. Audio SDL: efectos, música y configuración

El audio del cliente se organiza en dos clases. `SoundManager` posee el mixer de SDL_mixer, carga y reproduce recursos, y conserva los volúmenes. `SoundPlayer` conecta esos recursos con el estado del juego: consume señales de `GameState` para los efectos y selecciona la música según el menú, la zona o el final de partida. Ambos se construyen como parte de `Game`; en cada cuadro, `Game::execute` llama a `sound_player.update()` después de renderizar. El proyecto no crea un hilo propio para el audio: el código solicita la reproducción desde el hilo principal, mientras SDL_mixer y el backend de audio pueden gestionar internamente el dispositivo. Ver [game.cpp](../stardew/sdl_src/sdl_wrappers/game.cpp), [sound_manager.cpp](../stardew/sdl_src/audio/sound_manager.cpp) y [sound_player.cpp](../stardew/sdl_src/audio/sound_player.cpp).

### Efectos

El constructor de `SoundManager` registra identificadores y rutas de efectos en [assets/sfx](../stardew/assets/sfx): Cada efecto se carga como un `SDL2pp::Chunk` y queda guardado por identificador. `SoundPlayer` comprueba en cada actualización las señales de `GameState`, las limpia al consumirlas y reproduce los efectos de daño, intercambio de dinero, riego, arado, clic, ordeñe, corte y descubrimiento de mineral. La apertura y el cierre de cofres se detectan comparando si el panel está activo.

Los efectos se reproducen en canales del mixer. Si se vuelve a pedir el mismo identificador, se detiene su reproducción anterior; otros identificadores pueden sonar en paralelo. El parámetro de loops de `play_sound` es cero por defecto, por lo que estos efectos se reproducen una vez. Los errores al cargar un efecto se informan por `stderr`; no abortan la construcción del cliente.

### Música y TOML

La música se configura en [music.toml](../stardew/assets/music/music.toml), leído con `toml++` desde `SoundManager::load_music_config`. La tabla `[music]` admite pistas individuales `menu` y `endgame`; `[music.zones]` contiene listas de pistas para las claves `farm`, `market`, `mine` y `home`. Las rutas de la configuración son relativas a `assets/music`: se puede indicar solo el nombre del archivo o anteponer `assets/music/`. Una lista vacía deja esa zona sin música, como indica el comentario del TOML. Las entradas ausentes o archivos que no se pueden cargar no se convierten en pistas reproducibles.

`SoundPlayer` traduce la zona actual a una de esas claves: la zona inicial del mapa usa `farm`, las minas `mine`, `market` y `town` usan `market`, e interiores y `home` usan `home`. Si una zona del mapa declara su propia música, esa ruta prevalece sobre la lista de `music.toml` y se carga bajo demanda. Las pistas de zona se reproducen en orden, una por vez, y al terminar se avanza a la siguiente; al cambiar de zona se reinicia la selección desde la primera pista. Una lista vacía o una zona sin correspondencia no inicia música.

Las pistas de menú y final se solicitan con loops `-1` para repetirlas. Al abrir el menú se detiene la música de zona y, al cerrarlo, se retoma la correspondiente a la zona.

### Volumen y recursos

El mixer de `SDL2pp` se construye con los parámetros predeterminados de frecuencia, formato y canales de SDL_mixer, y un buffer de 4096. Los `Chunk` de efectos y los objetos `SDL2pp::Music` se conservan en mapas de `shared_ptr`, evitando volver a cargar el mismo identificador ya registrado. Para música, `Music` representa los archivos gestionados por SDL_mixer; los efectos usan `Chunk` y canales.

Hay tres valores locales, inicialmente al 20%: volumen general, efectos y música. El menú de configuración muestra esos porcentajes y permite subirlos o bajarlos en pasos de 5, limitados al intervalo 0–100. El volumen efectivo de efectos combina general y efectos; el de música combina general y música. Al cambiar los valores, `SoundManager` actualiza el volumen de la música y de los canales de efectos que siguen activos. Estos ajustes son estado local del cliente; no forman parte del estado autoritativo enviado por el servidor. Ver [dialogue_renderer.cpp](../stardew/sdl_src/renders/dialogue_renderer.cpp) y [input_handler.cpp](../stardew/sdl_src/handlers/input_handler.cpp).

## 9. Uso de IA

La IA fue de gran ayuda para esta parte, debido al poco conocimiento previo de la librería `SDL2pp`. Aunque aún así se busco información por cuenta propia, sirvió como apoyo para poder modularizar correctamente cada archivo correspondiente de esta librería y poder organizar mejor los archivos.

La parte mas importante donde se aprovechó el uso de esta herramienta, fue para los assets. Al no haber trabajado previamente con ellos, al querer recortar de manera adecuada cada una de las imagenes necesarias, se pasaban los assets a recortar (para hacer uso de `SDL2pp::Rect`) para que nos devuelva las coordenadas exactas para que queden limpios y bien recortados, debido a que, aunque buscamos assets por nuestra propia cuenta, varios de los dados por la cátedra, eran hojas de assets con muchos elementos a recortar, y esto fue de gran ayuda para acelerar el armado visual y calidad de las imagenes.

Por otro lado, sirvió para poder hacer uso de la librería `std::chrono` y poder mezclarla con las animaciones. Fue una parte que nos estaba costando, ya que nunca se habia trabajado con hojas de sprites anteriormente (tales como caminatas fluidas de personajes, de monstruos y de trampas), pero se pudo afrontar esta situación y agregar aprendizaje para nuevos proyectos.

Y por ultimo, otra sección que nos estaba costando debido al poco uso de la librería de `SDL2pp` fue con el tema del audio. Se hizo una investigacion para saber bien como funcionaba cada uno de los metodos y clases (tales como `SDL2pp/Chunk.hh`, `SDL2pp/Mixer.hh`, `SDL2pp/Music.hh`) para poder juntarlos entre si, y hacer que haya sonido dentro del juego. Por esta misma razon, se le planteó a la IA utilizar algo con lo que ya estabamos comodos (como un archivo `.toml`) para que el uso de la misma sea mas amena y entendible para nosotros.
