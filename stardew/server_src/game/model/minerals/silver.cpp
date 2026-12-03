#include "silver.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Silver::Silver(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const MineralsConfig& cfg):
        Mineral(id, zone, x, y, cfg.silver.hits), orc_pack_chance(cfg.silver_orc_pack_chance) {}

uint16_t Silver::item_type() const { return ITEM_SILVER; }

uint8_t Silver::kind() const { return MINERAL_SILVER; }

bool Silver::summons_orc_pack(std::mt19937& rng) const {
    std::bernoulli_distribution summons(orc_pack_chance);
    return summons(rng);
}
