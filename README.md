# TP Final Taller de Programación

[![Trailer del juego](https://img.youtube.com/vi/nlSJ9aIDiTs/maxresdefault.jpg)](https://www.youtube.com/watch?v=nlSJ9aIDiTs)

*Hacé click en la imagen para ver el trailer.*

## Integrantes

| Nombre | Padrón |
| --- | --- |
| Mateo Addesi | 112443 |
| Santiago Jakim | 112351 |
| Lorenzo Puchetta | 112706 |
| Luisina Tagliani | 112230 |

## 1. Instalación

Requiere Ubuntu/Debian. Desde la raíz del repo:

```bash
cd stardew
./install.sh
./install.sh --sin-dependencias  # si las dependencias ya están instaladas
```

Queda instalado en:

| Qué                        | Dónde                                  |
| -------------------------- | -------------------------------------- |
| Ejecutables                | `~/.local/bin`                         |
| Librerías de SDL           | `~/.local/lib/stardew_valley`          |
| Assets, mapas y partidas   | `~/.local/share/stardew_valley`        |
| Configuración del servidor | `~/.config/stardew_valley/server.toml` |

Si `~/.local/bin` no está en el `PATH`, agregar a `~/.bashrc`:

```bash
export PATH="$HOME/.local/bin:$PATH"
```

## Uso

```bash
taller_server <puerto>   # servidor
taller_cliente           # cliente: host y puerto se ingresan en el lobby
taller_editor            # editor de mapas
```

Los mapas incompletos no se cargan y el servidor lista lo que les falta.

Para actualizar, volver a correr `./install.sh --sin-dependencias`.
Reinstalar no borra los mapas viejos de `~/.local/share/stardew_valley/maps`.
Reinstalar reemplaza `~/.config/stardew_valley/server.toml` por la del repo.

## 2. **Thread, Queue y Socket**

- El thread, queue y socket utilizados (los cuales se encuentran en `common_src/`) pertenecen a la cátedra y fueron tomados del repositorio: https://github.com/eldipa/hands-on-threads y https://github.com/eldipa/hands-on-sockets-in-cpp respectivamente.
- Dichos códigos se encuentra bajo la licencia GNU General Public License v2.0 (GPLv2).

## 3. Documentación por parte de los integrantes

La documentación, como toma de decisiones sobre protocolos, armado de cliente y servidor, distribución de hilos y uso de SDL y QT, se encuentran en la carpeta [docs](/docs) escrita por los integrantes que realizaron dichas secciones del proyecto.

## 4. Manual de juego

### Conectarse a una partida

1. Iniciá el servidor con `taller_server <puerto>` (si todavía no está iniciado) y el cliente con `taller_cliente`.
2. En el lobby, ingresá tu nombre, la IP y el puerto del servidor y elegí **Conectar**.
3. En el menú principal podés crear una partida (nombre, mapa y personaje), cargar una sala disponible o unirte con un código de invitación. Al confirmar, se abre la partida.

### Controles básicos

- **Moverse:** `W`, `A`, `S`, `D` o las flechas.
- **Elegir objeto o herramienta:** teclas `1` a `9` para seleccionar un espacio del inventario.
- **Usar el objeto seleccionado:** `Espacio`. El resultado depende del objeto: la espada ataca; las herramientas y semillas realizan su acción correspondiente, como preparar la tierra, sembrar o regar.
- **Recoger:** `E` toma el objeto del suelo más cercano si está al alcance.
- **Chat:** `Enter` para escribir; `Enter` nuevamente para enviar.
  Si se desea mandar un mensaje privado a alguien, se debera escribir por chat `@<nombre del jugador> <mensaje>`.
- **Menú:** `Esc` para pausar y abrir el menú; `M` muestra u oculta el mapa de la zona.

Algunas interacciones también se realizan con el mouse sobre los elementos de la interfaz o del mundo, como interactuar con comerciantes, seleccionar el objeto a comprar o vender, entrar a zonas o dar regalos a otros jugadores.

### Editor de mapas

Ejecutá `taller_editor` para abrirlo. Elegí **Nuevo mundo** para empezar o **Abrir (.toml)** para editar un mapa existente. Desde el panel lateral podés cambiar de zona, seleccionar elementos de la paleta y editar las capas de suelo y objetos, colocar entidades o definir el punto de aparición. El botón derecho borra en el lienzo; también están disponibles el ajuste del tamaño de la zona y la visualización de colisiones. **Guardar (.toml)** exporta el mapa. Los mapas incompletos no se pueden cargar en una partida; el servidor informa qué datos faltan.
