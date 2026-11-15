#include "orc.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Orc::Orc(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats,
         double silver_drop_chance):
        Enemy(id, MONSTER_ORC, zone, x, y, stats), silver_drop_chance(silver_drop_chance) {}

std::optional<Item> Orc::roll_drop(std::mt19937& rng) const {
    std::bernoulli_distribution drops_silver(silver_drop_chance);
    if (!drops_silver(rng))
        return std::nullopt;
    return Item{.type = ITEM_SILVER, .quality = QUALITY_BASE, .quantity = 1};
}
