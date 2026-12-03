#ifndef STARDEW_VALLEY_CATALOG_TYPES_H
#define STARDEW_VALLEY_CATALOG_TYPES_H

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "map_types.h"


enum class TileLayer { Ground, Objects };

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
    bool flip_x = false;
    bool flip_y = false;
};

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

struct TileDef {
    uint16_t id = 0;
    std::string name;
    SpriteRef sprite;
    TileLayer layer = TileLayer::Ground;
    bool walkable = true;
    std::vector<ZoneKind> zones;
    Rgb color;
    std::vector<ColorSwap> recolor;
    std::vector<AutotileDef> autotiles;

    bool allowed_in(ZoneKind k) const {
        return std::find(zones.begin(), zones.end(), k) != zones.end();
    }
};

struct SolidArea {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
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
    int door_up = 0;  // filas que sube la puerta
    int door_column() const { return door_x >= 0 ? door_x : foot_w / 2; }

    std::optional<SolidArea> solid_area;

    SolidArea solid_area_at(int x, int y, int w, int h) const {
        if (!solid)
            return {};
        if (!solid_area)
            return {x, y, w, h};
        const int bottom = y + h - (foot_h - solid_area->y - solid_area->h);
        const int top = std::max(y, bottom - solid_area->h);
        const int left = x + std::min(solid_area->x, w);
        const int right = std::min(x + w, left + solid_area->w);
        return {left, top, std::max(0, right - left), std::max(0, bottom - top)};
    }
    std::vector<ZoneKind> zones;
    Rgb color;

    bool allowed_in(ZoneKind k) const {
        return std::find(zones.begin(), zones.end(), k) != zones.end();
    }
};

#endif
