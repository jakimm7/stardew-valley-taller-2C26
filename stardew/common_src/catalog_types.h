//
// Created by lorenzopuchetta on 3/11/26.
//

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

    bool allowed_in(ZoneKind k) const {
        return std::find(zones.begin(), zones.end(), k) != zones.end();
    }
};

// Rectangulo en celdas. En EntityDef es la parte de la huella que bloquea (relativa a su esquina
// superior izquierda); CollisionCalculator lo usa tambien en coordenadas de la zona.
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
    int door_column() const { return door_x >= 0 ? door_x : foot_w / 2; }

    // Parte de la huella que bloquea. Sin solid_area, si es solid bloquea toda la huella
    // (arboles, cercas...).
    std::optional<SolidArea> solid_area;

    // Parte solida de una entidad colocada en (x, y) con huella w x h, en celdas de la zona.
    // Se mide desde la BASE de la huella (donde se apoya el dibujo) y nunca se sale de ella: asi un
    // mapa guardado con otro tamaño de huella no corre lo solido afuera del edificio.
    SolidArea solid_area_at(int x, int y, int w, int h) const {
        if (!solid)
            return {};
        if (!solid_area)
            return {x, y, w, h};
        const int bottom = y + h - (foot_h - solid_area->y - solid_area->h);  // primera fila libre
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

#endif  // STARDEW_VALLEY_CATALOG_TYPES_H
