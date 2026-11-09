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
        if (crop) {
            ent.kind = static_cast<uint8_t>(crop->seed_type());
            ent.state = crop->is_mature() ? CROP_STATE_MATURE : CROP_STATE_GROWING;
        } else {
            ent.kind = ITEM_NONE;
            ent.state = CROP_STATE_GROWING;
        }
        entities.push_back(ent);
    }
    return entities;
}

std::vector<TileSave> FarmLand::to_save() const {
    std::vector<TileSave> tiles;
    for (const auto& [tile, crop]: tilled_tiles) {
        TileSave save{.x = tile.first, .y = tile.second};
        if (crop) {
            save.seed = crop->seed_type();
            save.days_grown = crop->get_days_grown();
            save.watered = crop->is_watered();
        }
        tiles.push_back(save);
    }
    return tiles;
}

void FarmLand::load(const std::vector<TileSave>& tiles, const CropsConfig& crops_config) {
    tilled_tiles.clear();
    for (const TileSave& tile: tiles) {
        std::optional<Crop> crop;
        if (tile.seed != ITEM_NONE)
            crop = Crop::from_save(tile.seed, tile.days_grown, tile.watered, crops_config);
        tilled_tiles.emplace(std::pair{tile.x, tile.y}, crop);
    }
}

bool FarmLand::water(uint16_t tile_x, uint16_t tile_y) {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    return tile != tilled_tiles.end() && tile->second && tile->second->water();
}

std::optional<uint16_t> FarmLand::mature_harvest(uint16_t tile_x, uint16_t tile_y) const {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    if (tile == tilled_tiles.end() || !tile->second || !tile->second->is_mature())
        return std::nullopt;
    return tile->second->harvest_item();
}

void FarmLand::clear_crop(uint16_t tile_x, uint16_t tile_y) {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    if (tile != tilled_tiles.end())
        tile->second.reset();
}

void FarmLand::advance_day() {
    for (auto& [tile, crop]: tilled_tiles) {
        if (crop)
            crop->grow_one_day();
    }
}
