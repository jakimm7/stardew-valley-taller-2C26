#include "gold.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Gold::Gold(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const MineralsConfig& cfg):
        Mineral(id, zone, x, y, cfg.gold.hits) {}

uint16_t Gold::item_type() const { return ITEM_GOLD_ORE; }

uint8_t Gold::kind() const { return MINERAL_GOLD; }
