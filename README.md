# TP Final Taller de Programación

## Instalación

Requiere Ubuntu/Debian. Desde la raíz del repo:

```bash
cd stardew
./install.sh
./install.sh --sin-dependencias  # si las dependencias ya están instaladas
```

Queda instalado en:

| Qué | Dónde |
|---|---|
| Ejecutables | `~/.local/bin` |
| Librerías de SDL | `~/.local/lib/stardew_valley` |
| Assets, mapas y partidas | `~/.local/share/stardew_valley` |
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

## **Thread, Queue y Socket**

- El thread, queue y socket utilizados (los cuales se encuentran en `common_src/`) pertenecen a la cátedra y fueron tomados del repositorio: https://github.com/eldipa/hands-on-threads y https://github.com/eldipa/hands-on-sockets-in-cpp respectivamente.
- Dichos códigos se encuentra bajo la licencia GNU General Public License v2.0 (GPLv2).
