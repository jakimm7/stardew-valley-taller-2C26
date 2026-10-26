## Composición de SDL

La composición hasta el momento para el uso de la libreria **SDL2pp** se compone de los siguientes archivos:

### **1. _game_state_**

Esta clase actúa como **la fuente de verdad local del cliente**. Es responsable de mantener y actualizar el estado de todas las entidades del juego (posiciones, direcciones y animaciones) a medida que llegan los mensajes del servidor. Al operar en un entorno multihilo, donde el hilo de red actualiza datos mientras el hilo principal los lee para dibujar, implementa mecanismos de sincronización mediante `locks` (`std::mutex`). Esto garantiza el **thread-safety**, evita race conditions y asegura que el motor de renderizado siempre consuma una versión consistente y estable del mundo.

#### Decisiones de diseño

- Se optó por utilizar un `std::unordered_map` para almacenar las entidades en lugar de un `std::vector`. Esto permite que cuando el servidor envía una actualización de movimiento, la búsqueda y modificación del personaje a través de su id tenga una **complejidad algorítmica constante de O(1)**

- En lugar de mantener el mutex bloqueado durante todo el proceso de renderizado, el método `get_copy()` bloquea el acceso solo una fracción de segundo para hacer una copia del estado actual. Esto permite que el _Receiver_ siga procesando mensajes del servidor en segundo plano sin interrupciones.

### **2. _texture_manager_**

Esta clase implementa un **sistema de caché para la gestión eficiente de los recursos gráficos**. Su propósito fundamental es evitar la carga redundante de archivos desde el disco duro en cada frame. Cuando el juego solicita una imagen, la clase verifica si ya fue procesada. Si es la primera vez, la decodifica, la transfiere a la memoria de la placa de video (**VRAM**) como una textura de SDL, y la almacena. Esto garantiza un rendimiento óptimo, manteniendo un flujo de juego fluido y evitando la saturación de la memoria RAM y del procesador.

#### Decisiones de diseño

- Se implementó el patrón de diseño estructural _Flyweight_ para evitar la duplicación de objetos pesados en memoria. Múltiples entidades (por ejemplo, 50 enemigos iguales) comparten la misma referencia exacta en memoria a una única textura.

- Se decidió utilizar `std::shared_ptr` tanto para las _Surface_ temporales como para las _Texture_ cacheadas. Esto delega la liberación de la memoria a la biblioteca estándar de C++, garantizando que no existan memory leaks al cerrar el juego o cambiar de mapa.

- El gestor descarta inmediatamente las _Surface_ (alojadas en la RAM y procesadas por la CPU) luego de convertirlas, almacenando únicamente su contraparte _Texture_ para garantizar que el renderizado dependa exclusivamente de la aceleración por hardware (delegada por la GPU).

### **3. _game_**

Es **el núcleo orquestador del cliente y la clase encargada de gestionar el Game Loop**. Funciona como el punto de integración entre la vista gráfica, la interacción del usuario y la comunicación por red. Sus responsabilidades se dividen en tres pilares: capturar los eventos del sistema y el teclado para encolar comandos hacia el servidor, procesar las respuestas entrantes para actualizar el modelo, y finalmente coordinar la composición de la pantalla delegando el dibujado al motor de SDL (renderizar).

#### Decisiones de diseño

- Se decidió que el _Game Loop_ principal no debe bloquearse jamás esperando a la red. Por ello, el método `process_server_messages()` utiliza un enfoque de lectura no bloqueante (`try_pop()`). Si hay mensajes del servidor, los procesa. Si no los hay, el juego sigue su curso dibujando el último estado conocido, evitando que la pantalla se congele si hay lag en la conexión.

- Al inicializar el renderer, se le aplicó el flag `SDL_RENDERER_PRESENTVSYNC`. Esta decisión lógica delega el control de los fotogramas (FPS) al monitor del usuario. Evita que el `while(running)` corra a millones de iteraciones por segundo y consuma el 100% de la CPU.
