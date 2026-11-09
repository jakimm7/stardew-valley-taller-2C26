#ifndef FARM_LAND_H
#define FARM_LAND_H

#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "../../../common_src/dtos.h"
#include "../game_saver.h"

#include "crop.h"

class FarmLand {
private:
    std::map<std::pair<uint16_t, uint16_t>, std::optional<Crop>> tilled_tiles;

public:
    bool till(uint16_t tile_x, uint16_t tile_y);
    bool is_tilled(uint16_t tile_x, uint16_t tile_y) const;
    bool plant(uint16_t tile_x, uint16_t tile_y, const Crop& crop);
    std::vector<EntityDTO> to_entity_dtos() const;
    std::vector<TileSave> to_save() const;
    void load(const std::vector<TileSave>& tiles);
};

#endif
