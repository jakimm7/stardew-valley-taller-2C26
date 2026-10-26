## Decisiones de diseño relevantes

El diseño de la capa de red del cliente adopta dos paradigmas distintos dependiendo del contexto y las necesidades de dominio de la aplicación. Se evitó aplicar un modelo asincrónico global para no introducir sobreingeniería en interfaces donde no aporta valor.

### 1. Fase Pre-Juego: Lobby (Modelo Sincrónico)
La interfaz gráfica (Qt) representa un estado **local, individual y privado** para el usuario. Navegar menús y configurar partidas son acciones puramente transaccionales.

*   **Decisión:** El `lobby_backend` interactúa de forma directa y bloqueante con el socket mediante el `ClientProtocol`.
*   **Flujo:** Al emitir una acción (ej. `CREATE_GAME`), el hilo principal de la UI envía la petición, se bloquea brevemente en `receive_operation_response()`, procesa el DTO devuelto y transiciona de pantalla.
*   **Ventajas:**
    *   **Simplicidad y Robustez:** Evita la necesidad de levantar hilos dedicados (`ClientSender`/`ClientReceiver`) y sincronizar colas de mensajes (`try_pop`) en la UI.
    *   **Eliminación de Polling:** No se requieren "ticks" ni *timers* en Qt para consultar el estado de una cola. Los datos bajo demanda (como `refreshRoomTable`) obtienen el estado actual del servidor únicamente cuando el usuario lo solicita.
    *   **Manejo de Errores Limpio:** Al ser bloqueante, cualquier falla de red se ataja en el momento mediante el patrón `runGuarded`, alertando al usuario al instante sin complejas condiciones de carrera (*race conditions*).

### 2. Fase In-Game: Simulación SDL2 (Modelo Asincrónico)
Una vez que el usuario ingresa a una partida, las reglas del dominio cambian drásticamente. El cliente deja de ser una interfaz aislada y pasa a formar parte de un **estado de mundo compartido** con múltiples usuarios.

*   **Decisión:** Se realiza el *Handover* (traspaso) del socket vivo hacia el motor SDL2. Aquí recién se instancian los hilos dedicados `ClientSender` y `ClientReceiver`.
### 3. Transparencia con el Servidor
Cabe destacar que esta dualidad arquitectónica es **exclusiva del cliente**.
El servidor siempre opera bajo un paradigma multihilo asincrónico (`Acceptor`, `ClientHandler`, `ServerReceiver` y `ServerSender`).
Cuando el Lobby envía una petición bloqueante, el servidor la procesa con sus hilos internos, delega la acción al `lobby_handler`, inserta la respuesta (`STATUS_OK`) en la `client_queue`, y el `ServerSender` la despacha. Para el cliente (Lobby), esta interacción asincrónica del servidor es completamente transparente y se percibe como una simple transacción de petición-respuesta.
