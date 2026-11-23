#ifndef STARDEW_VALLEY_WORLD_MAP_IO_H
#define STARDEW_VALLEY_WORLD_MAP_IO_H
#include <string>

#include "world_map.h"

class WorldMapIO {
public:
    static void save(const std::string& filepath, const WorldMap& world);

    static WorldMap load(const std::string& filepath);

    static WorldMap load_from_string(const std::string& text);
};
#endif  // STARDEW_VALLEY_WORLD_MAP_IO_H
