//
// Created by lorenzopuchetta on 3/11/26.
//

#ifndef STARDEW_VALLEY_TILE_CATALOG_H
#define STARDEW_VALLEY_TILE_CATALOG_H
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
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
    std::string sheet; // recorte dentro de una hoja
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

// Borde automatico de un piso contra otro (autotiling). Las piezas salen de la misma hoja
// que el piso: un bloque de 3x3 (esquinas, bordes y centro) y otro de 2x2 con las esquinas
// interiores, en orden: arriba-izq, arriba-der, abajo-izq, abajo-der.
struct ColorSwap {
    Rgb from;
    Rgb to;
};

struct AutotileDef {
    uint16_t over = 0;  // piso vecino contra el que se dibuja este borde
    int block_x = 0;
    int block_y = 0;
    int inner_x = 0;
    int inner_y = 0;
    // Colores a reemplazar en las piezas: permite reusar el borde de otro piso
    // (por ejemplo, el de arena sobre pasto, cambiando la arena por tierra).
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
    std::vector<AutotileDef> autotiles;  // vacio: el piso se dibuja siempre igual

    bool allowed_in(ZoneKind z) const;
 };

struct EntityDef {
    std::string type;
    std::string name;
    SpriteRef sprite;
    int foot_w = 1;             // footprint en tiles (lo que ocupa/bloquea)
    int foot_h = 1;
    bool solid = true;          // lo usa map_rules::compute_collision
    bool unique = false;        // max 1 por zona: colocarla de nuevo la mueve
    bool needs_id = false;
    std::vector<ZoneKind> zones;
    Rgb color;

    bool allowed_in(ZoneKind z) const;
};

// Catalogo de todo lo que se puede colocar en un mapa (assets/tiles.toml).
class TileCatalog {
public:
    static TileCatalog load(const std::string& path);

    const std::vector<TileDef>& tiles() const { return tiles_; }
    const std::vector<EntityDef>& entities() const { return entities_; }

    const TileDef* find_tile(uint16_t id) const;
    const EntityDef* find_entity(const std::string& type) const;

    bool is_walkable(uint16_t id) const;
    uint16_t default_ground_for(ZoneKind kind) const;

private:

    std::vector<TileDef> tiles_;
    std::vector<EntityDef> entities_;
    std::unordered_map<uint16_t, size_t> tile_index_;
    std::unordered_map<std::string, size_t> entity_index_;

    std::array<uint16_t, 4> default_ground_{1, 1, 1, 1};
};
#endif //STARDEW_VALLEY_TILE_CATALOG_H
