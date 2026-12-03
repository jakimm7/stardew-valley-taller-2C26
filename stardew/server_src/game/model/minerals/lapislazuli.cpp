#include "lapislazuli.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Lapislazuli::Lapislazuli(uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                         const MineralsConfig& cfg):
        Mineral(id, zone, x, y, cfg.lapislazuli.hits), break_chance(cfg.lapislazuli_break_chance) {}

uint16_t Lapislazuli::item_type() const { return ITEM_LAPISLAZULI; }

uint8_t Lapislazuli::kind() const { return MINERAL_LAPISLAZULI; }

std::optional<Item> Lapislazuli::roll_drop(std::mt19937& rng) const {
    std::bernoulli_distribution breaks(break_chance);
    if (breaks(rng))
        return std::nullopt;
    return Mineral::roll_drop(rng);
}
