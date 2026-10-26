## Especificación del Dominio SESSION_ADMIN
El dominio `SESSION_ADMIN` es el encargado de gestionar el ciclo de vida del cliente antes de ingresar al bucle principal de simulación (juego). Maneja la obtención de metadatos (mapas, partidas activas) y las operaciones de creación, unión y desconexión segura.

A continuación, se detalla el payload esperado.

### 1. **LIST_MAPS (Listar mapas disponibles)** 
**Descripción:** El cliente solicita la lista de mapas configuradas en el servidor para poblar la interfaz de creción de partidas (`combo_maps`).

- **Envío (OperationDTO):** `domain` = SESSION_ADMIN, `action` = LIST_MAPS

- **Respuesta (ServerResponseDTO):** `domain`, `action`, `status`, `count` (uint16), y un vector iterado de `[map_id (uint8), name (string)]`.


### 2. LIST_GAMES (Listar Partidas Activas)

**Descripción:** El cliente solicita la lista de salas disponibles que esperan jugadores para llenar la tabla visual (`table_rooms`).

- **Envío (OperationDTO):** `domain` = SESSION_ADMIN, `action` = LIST_GAMES, `player_name`
- **Respuesta (ServerResponseDTO):** `domain`, `action`, `status`, `count` (uint16), y un vector iterado de `[game_id (uint16), game_name (string), players_count (uint8)]`.

### 3. CREATE_GAME (Crear Nueva Partida)

**Descripción:** El cliente solicita crear una sala nueva asignando un mapa específico y el nombre de la partida.

- **Envío (OperationDTO):** `domain` = SESSION_ADMIN, `action` = CREATE_GAME, `map_id`, `game_name`, `player_name`
- **Respuesta (ServerResponseDTO):** `domain`, `action`, `status`, `target_id` (game_id asignado), `actor_id` (player_id asignado), `map_id`, `message` (motivo de rechazo en caso de error).

### 4. JOIN_GAME (Unirse por Código)

**Descripción:** Intento de unirse a una partida multijugador mediante un código alfanumérico (ej. "A1B2C").

- **Envío (OperationDTO):** `domain` = SESSION_ADMIN, `action` = JOIN_GAME, `join_code`, `player_name`
- **Respuesta (ServerResponseDTO):** Retorna los IDs necesarios para que SDL2 inicie el renderizado del mapa. Igual a `CREATE_GAME`.

### 5. LOAD_GAME (Unirse desde Lista)

**Descripción:** Unión a una partida existente seleccionada directamente desde la tabla del lobby (enviando el ID de la partida en lugar del código).

- **Envío (OperationDTO):** `domain` = SESSION_ADMIN, `action` = LOAD_GAME, `target_id` (game_id de la partida)
- **Respuesta (ServerResponseDTO):** Retorna la confirmación y el `actor_id` asignado al cliente. Igual a `CREATE_GAME`.

### 6. EXIT_CLIENT (Desconexión Controlada)

**Descripción:** El cliente notifica al servidor que cerrará la ventana del lobby mediante la "X" sin ingresar a ninguna partida.

- **Envío (OperationDTO):** `domain` = SESSION_ADMIN, `action` = EXIT_CLIENT
- **Respuesta:** No hay envío de `ServerResponseDTO`. El servidor limpia la conexión, elimina colas asociadas y cierra el socket del lado del backend de forma limpia.
