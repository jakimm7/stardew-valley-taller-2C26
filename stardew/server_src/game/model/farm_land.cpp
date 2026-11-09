#include "farm_land.h"

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

bool FarmLand::till(uint16_t tile_x, uint16_t tile_y) {
    return tilled_tiles.try_emplace({tile_x, tile_y}).second;
}

bool FarmLand::is_tilled(uint16_t tile_x, uint16_t tile_y) const {
    return tilled_tiles.contains({tile_x, tile_y});
}

bool FarmLand::plant(uint16_t tile_x, uint16_t tile_y, const Crop& crop) {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    if (tile == tilled_tiles.end() || tile->second)
        return false;
    tile->second = crop;
    return true;
}

std::vector<EntityDTO> FarmLand::to_entity_dtos() const {
    std::vector<EntityDTO> entities;
    uint16_t id = 0;
    for (const auto& [tile, crop]: tilled_tiles) {
        const auto& [tile_x, tile_y] = tile;
        EntityDTO ent{};
        ent.entity_id = id++;
        ent.type = ENTITY_TYPE_SOIL;
        ent.pos_x = static_cast<uint16_t>(tile_x * TILE_SIZE);
        ent.pos_y = static_cast<uint16_t>(tile_y * TILE_SIZE);
        entities.push_back(ent);
    }
    return entities;
}

std::vector<TileSave> FarmLand::to_save() const {
    std::vector<TileSave> tiles;
    for (const auto& [tile, crop]: tilled_tiles)
        tiles.push_back({.x = tile.first, .y = tile.second});
    return tiles;
}

void FarmLand::load(const std::vector<TileSave>& tiles) {
    tilled_tiles.clear();
    for (const TileSave& tile: tiles) tilled_tiles.try_emplace({tile.x, tile.y});
}
