//
// Created by lorenzopuchetta on 3/11/26.
//

#ifndef STARDEW_VALLEY_WORLD_MAP_IO_H
#define STARDEW_VALLEY_WORLD_MAP_IO_H
#include <string>

#include "world_map.h"

namespace WorldMapIO {
    // Guarda el mapa en formato TOML
    // Aca lanzamos std::runtime_error si la estructura del mundo es invalido o falla de escritura.
    void save (const std::string& filepath, const WorldMap& world);

    // Carga y valida el mapa desde un archivo TOML
    // Aca lanzamos std::runtime_error si el archivo no existe, el formato es invalido o falla la validación.
    WorldMap load(const std::string& filepath);

    // Igual que load, pero parsea el TOML ya leido (por ejemplo, el recibido del servidor).
    WorldMap load_from_string(const std::string& text);
}
#endif //STARDEW_VALLEY_WORLD_MAP_IO_H
