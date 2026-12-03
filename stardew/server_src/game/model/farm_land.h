#ifndef FARM_LAND_H
#define FARM_LAND_H

#include <cstdint>
#include <map>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "../../../common_src/dtos.h"
#include "../game_saver.h"

#include "crop.h"
#include "item.h"

class FarmLand {
private:
    std::map<std::pair<uint16_t, uint16_t>, std::optional<Crop>> tilled_tiles;

public:
    bool till(uint16_t tile_x, uint16_t tile_y);
    bool is_tilled(uint16_t tile_x, uint16_t tile_y) const;
    bool plant(uint16_t tile_x, uint16_t tile_y, const Crop& crop);

    bool water(uint16_t tile_x, uint16_t tile_y, uint16_t minute);
    uint16_t water_all();
    std::optional<Item> mature_harvest(uint16_t tile_x, uint16_t tile_y, uint16_t minute,
                                       const CropQualityConfig& cfg, std::mt19937& rng) const;
    void clear_crop(uint16_t tile_x, uint16_t tile_y);
    bool clear_withered(uint16_t tile_x, uint16_t tile_y);
    uint16_t advance_day();
    uint16_t thirsty_crops(uint16_t minute) const;
    bool window_changed(uint16_t previous_minute, uint16_t minute) const;
    const Crop* crop_at(uint16_t tile_x, uint16_t tile_y) const;

    std::vector<EntityDTO> to_entity_dtos(uint16_t minute) const;
    std::vector<TileSave> to_save() const;
    void load(const std::vector<TileSave>& tiles, const CropsConfig& crops_config);
};

#endif
