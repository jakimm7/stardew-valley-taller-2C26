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

    bool allowed_in(ZoneKind k) const { return std::find(zones.begin(), zones.end(), k) != zones.end(); }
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

    // Fila (relativa a la huella) donde termina lo solido: un personaje con los pies mas arriba
    // esta detras de la entidad.
    int solid_bottom() const { return solid_area ? solid_area->y + solid_area->h : foot_h; }
    std::vector<ZoneKind> zones;
    Rgb color;

    bool allowed_in(ZoneKind k) const { return std::find(zones.begin(), zones.end(), k) != zones.end(); }
};

#endif  // STARDEW_VALLEY_CATALOG_TYPES_H
