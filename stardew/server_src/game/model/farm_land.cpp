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

std::vector<EntityDTO> FarmLand::to_entity_dtos(uint16_t minute) const {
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
            ent.state = crop->growth_state();
            // "regado" = sigue creciendo y no pide agua en esta ventana (el cliente muestra el
            // aviso)
            ent.watered = !crop->is_mature() && !crop->is_withered() && !crop->needs_water(minute);
        } else {
            ent.kind = ITEM_NONE;
            ent.state = CROP_STATE_SPROUT;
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
            save.watered = crop->get_waterings_today() > 0;
            save.days_dry = crop->get_days_dry();
            save.withered = crop->is_withered();
            save.waterings_today = crop->get_waterings_today();
            save.last_watered_window = crop->get_last_watered_window();
            save.water_delay_total = crop->get_water_delay_total();
            save.days_needing_water = crop->get_days_needing_water();
            save.days_waiting_harvest = crop->get_days_waiting_harvest();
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
            crop = Crop::from_save(tile, crops_config);
        tilled_tiles.emplace(std::pair{tile.x, tile.y}, crop);
    }
}

bool FarmLand::water(uint16_t tile_x, uint16_t tile_y, uint16_t minute) {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    return tile != tilled_tiles.end() && tile->second && tile->second->water(minute);
}

uint16_t FarmLand::water_all() {
    uint16_t watered = 0;
    for (auto& [tile, crop]: tilled_tiles) {
        if (crop && crop->water_whole_day())
            watered++;
    }
    return watered;
}

std::optional<Item> FarmLand::mature_harvest(uint16_t tile_x, uint16_t tile_y, uint16_t minute,
                                             const CropQualityConfig& cfg,
                                             std::mt19937& rng) const {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    if (tile == tilled_tiles.end() || !tile->second || !tile->second->is_mature())
        return std::nullopt;
    const Crop& crop = *tile->second;
    return Item{.type = crop.harvest_item(),
                .quality = crop.harvest_quality(minute, cfg, rng),
                .quantity = 1};
}

void FarmLand::clear_crop(uint16_t tile_x, uint16_t tile_y) {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    if (tile != tilled_tiles.end())
        tile->second.reset();
}

bool FarmLand::clear_withered(uint16_t tile_x, uint16_t tile_y) {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    if (tile == tilled_tiles.end() || !tile->second || !tile->second->is_withered())
        return false;
    tile->second.reset();
    return true;
}

uint16_t FarmLand::advance_day() {
    uint16_t withered = 0;
    for (auto& [tile, crop]: tilled_tiles) {
        if (crop && crop->grow_one_day())
            withered++;
    }
    return withered;
}

uint16_t FarmLand::thirsty_crops(uint16_t minute) const {
    uint16_t thirsty = 0;
    for (const auto& [tile, crop]: tilled_tiles) {
        if (crop && crop->needs_water(minute))
            thirsty++;
    }
    return thirsty;
}

bool FarmLand::window_changed(uint16_t previous_minute, uint16_t minute) const {
    for (const auto& [tile, crop]: tilled_tiles) {
        if (crop && !crop->is_mature() && !crop->is_withered() &&
            crop->window_at(previous_minute) != crop->window_at(minute))
            return true;
    }
    return false;
}

const Crop* FarmLand::crop_at(uint16_t tile_x, uint16_t tile_y) const {
    auto tile = tilled_tiles.find({tile_x, tile_y});
    if (tile == tilled_tiles.end() || !tile->second)
        return nullptr;
    return &*tile->second;
}
