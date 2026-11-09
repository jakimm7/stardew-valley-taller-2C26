#ifndef FARM_LAND_H
#define FARM_LAND_H

#include <cstdint>
#include <set>
#include <utility>
#include <vector>

#include "../../../common_src/dtos.h"
#include "../game_saver.h"

class FarmLand {
private:
    std::set<std::pair<uint16_t, uint16_t>> tilled_tiles;

public:
    bool till(uint16_t tile_x, uint16_t tile_y);
    bool is_tilled(uint16_t tile_x, uint16_t tile_y) const;
    std::vector<EntityDTO> to_entity_dtos() const;
    std::vector<TileSave> to_save() const;
    void load(const std::vector<TileSave>& tiles);
};

#endif
