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

#include "catalog_types.h"

// Catalogo de todo lo que se puede poner en un mapa.
class TileCatalog {
public:

    static TileCatalog load(const std::string& path);

    const std::vector<TileDef>& tiles() const { return tile_defs; }
    const std::vector<EntityDef>& entities() const { return entity_defs; }

    const TileDef* find_tile(uint16_t id) const;
    const EntityDef* find_entity(const std::string& type) const;

    // EMPTY_TILE es caminable; un id desconocido no.
    bool is_walkable(uint16_t id) const;
    uint16_t default_ground_for(ZoneKind kind) const;

private:
    std::vector<TileDef> tile_defs;
    std::vector<EntityDef> entity_defs;
    std::unordered_map<uint16_t, size_t> tile_index;
    std::unordered_map<std::string, size_t> entity_index;
    std::array<uint16_t, 4> default_ground{1, 1, 1, 1};  // indexado por ZoneKind

    void add_tile(TileDef def);
    void add_entity(EntityDef def);
    void set_default_ground(ZoneKind kind, uint16_t tile_id);
};

#endif  // STARDEW_VALLEY_TILE_CATALOG_H
