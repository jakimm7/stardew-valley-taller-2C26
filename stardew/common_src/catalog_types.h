//
// Created by lorenzopuchetta on 3/11/26.
//

#ifndef STARDEW_VALLEY_CATALOG_TYPES_H
#define STARDEW_VALLEY_CATALOG_TYPES_H

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "map_types.h"



enum class TileLayer {
    Ground,
    Objects
};

struct Rgb {
    int r = 100;
    int g = 100;
    int b = 100;
};

struct SpriteRef {
    std::string sheet;
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

// Reemplaza un color por otro al recortar una pieza de borde.
struct ColorSwap {
    Rgb from;
    Rgb to;
};


struct AutotileDef {
    uint16_t over = 0;
    int block_x = 0;
    int block_y = 0;
    int inner_x = 0;
    int inner_y = 0;
    std::vector<ColorSwap> recolor;
};

// Lo que se puede pintar en una celda (capa ground u objects).
struct TileDef {
    uint16_t id = 0;
    std::string name;
    SpriteRef sprite;
    TileLayer layer = TileLayer::Ground;
    bool walkable = true;
    std::vector<ZoneKind> zones;
    Rgb color;
    std::vector<ColorSwap> recolor;  // colores que se cambian en el sprite base
    std::vector<AutotileDef> autotiles;

    bool allowed_in(ZoneKind k) const { return std::find(zones.begin(), zones.end(), k) != zones.end(); }
};


struct EntityDef {
    std::string type;
    std::string name;
    SpriteRef sprite;
    int foot_w = 1;
    int foot_h = 1;
    bool solid = true;
    bool unique = false;
    int door_x = -1;
    int door_w = 1;
    int door_column() const { return door_x >= 0 ? door_x : foot_w / 2; }
    std::vector<std::string> collision;

    bool blocks(int dx, int dy) const {
        if (collision.empty()) return solid;
        if (dy < 0 || dy >= static_cast<int>(collision.size())) return solid;
        if (dx < 0 || dx >= static_cast<int>(collision[dy].size())) return solid;
        return collision[dy][dx] == '#';
    }
    std::vector<ZoneKind> zones;
    Rgb color;

    bool allowed_in(ZoneKind k) const { return std::find(zones.begin(), zones.end(), k) != zones.end(); }
};

#endif  // STARDEW_VALLEY_CATALOG_TYPES_H
