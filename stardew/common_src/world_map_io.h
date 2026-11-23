//
// Created by lorenzopuchetta on 3/11/26.
//

#ifndef STARDEW_VALLEY_WORLD_MAP_IO_H
#define STARDEW_VALLEY_WORLD_MAP_IO_H
#include <string>

#include "world_map.h"

// Lectura y escritura de mundos en TOML. Es la unica parte del codigo que conoce el formato.
class WorldMapIO {
public:
    // Guarda el mapa en formato TOML
    static void save(const std::string& filepath, const WorldMap& world);

    // Carga y valida el mapa desde un archivo TOML
    static WorldMap load(const std::string& filepath);

    // Igual que load, pero parsea el TOML ya leido (por ejemplo, el recibido del servidor).
    static WorldMap load_from_string(const std::string& text);
};
#endif  // STARDEW_VALLEY_WORLD_MAP_IO_H
