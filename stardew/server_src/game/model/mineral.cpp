#include "mineral.h"

#include <vector>

#include "../../../common_src/protocol_constants.h"
#include "minerals/coal.h"
#include "minerals/gold.h"
#include "minerals/lapislazuli.h"
#include "minerals/silver.h"

using namespace Protocol_constants;

Mineral::Mineral(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, uint16_t hits):
        id(id), zone(zone), x(x), y(y), hits_left(hits), max_hits(hits) {}

bool Mineral::hit() {
    if (is_broken())
        return false;
    hits_left--;
    return is_broken();
}

std::optional<Item> Mineral::roll_drop(std::mt19937&) const {
    return Item{.type = item_type(), .quality = QUALITY_BASE, .quantity = 1};
}

bool Mineral::summons_orc_pack(std::mt19937&) const { return false; }

EntityDTO Mineral::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = id;
    ent.type = ENTITY_TYPE_ROCK;
    ent.kind = kind();
    ent.pos_x = x;
    ent.pos_y = y;
    ent.hp = hits_left;
    ent.max_hp = max_hits;
    return ent;
}

std::unique_ptr<Mineral> make_random_mineral(uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                                             int level, const MineralsConfig& cfg,
                                             std::mt19937& rng) {
    const bool gold_allowed = level >= cfg.gold_min_level;
    const std::vector<double> weights = {double(cfg.coal.weight), double(cfg.lapislazuli.weight),
                                         double(cfg.silver.weight),
                                         gold_allowed ? double(cfg.gold.weight) : 0.0};
    std::discrete_distribution<int> pick(weights.begin(), weights.end());
    switch (pick(rng)) {
        case 1:
            return std::make_unique<Lapislazuli>(id, zone, x, y, cfg);
        case 2:
            return std::make_unique<Silver>(id, zone, x, y, cfg);
        case 3:
            return std::make_unique<Gold>(id, zone, x, y, cfg);
        default:
            return std::make_unique<Coal>(id, zone, x, y, cfg);
    }
}
