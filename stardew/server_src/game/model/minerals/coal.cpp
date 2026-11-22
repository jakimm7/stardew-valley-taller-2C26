#include "coal.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Coal::Coal(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const MineralsConfig& cfg):
        Mineral(id, zone, x, y, cfg.coal.hits) {}

uint16_t Coal::item_type() const { return ITEM_COAL; }

uint8_t Coal::kind() const { return MINERAL_COAL; }
