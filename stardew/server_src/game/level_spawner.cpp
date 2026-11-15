#include "level_spawner.h"

#include <algorithm>

#include "../../common_src/map_constants.h"
#include "model/enemies/orc.h"
#include "model/enemies/skeleton.h"

using namespace MapConstants;

namespace {
constexpr int MAX_TILE_TRIES = 100;
}

LevelSpawner::LevelSpawner(const EnemiesConfig& cfg) {
    rules.push_back({cfg.spawn.skeleton, [&cfg](uint16_t id, uint8_t zone, uint16_t x, uint16_t y) {
                         return std::make_unique<Skeleton>(id, zone, x, y, cfg.skeleton);
                     }});
    rules.push_back({cfg.spawn.orc, [&cfg](uint16_t id, uint8_t zone, uint16_t x, uint16_t y) {
                         return std::make_unique<Orc>(id, zone, x, y, cfg.orc,
                                                      cfg.orc_silver_drop_chance);
                     }});
}

std::optional<std::pair<uint16_t, uint16_t>> LevelSpawner::random_free_position(const Zone& level,
                                                                                std::mt19937& rng) {
    std::uniform_int_distribution<int> col(0, level.get_cols() - 1);
    std::uniform_int_distribution<int> row(0, level.get_rows() - 1);
    for (int i = 0; i < MAX_TILE_TRIES; i++) {
        const int tile_x = col(rng);
        const int tile_y = row(rng);
        if (level.is_walkable(tile_x, tile_y))
            return std::make_pair(std::min<int>(tile_x * TILE_SIZE, MAX_POS_X),
                                  std::min<int>(tile_y * TILE_SIZE, MAX_POS_Y));
    }
    return std::nullopt;
}

void LevelSpawner::populate(const Zone& level, uint8_t zone, int depth, uint16_t& next_id,
                            std::mt19937& rng, std::vector<std::unique_ptr<Enemy>>& enemies) const {
    for (const SpawnRule& rule: rules) {
        const int amount = rule.count.base + rule.count.per_level * depth;
        for (int i = 0; i < amount; i++) {
            if (auto position = random_free_position(level, rng))
                enemies.push_back(rule.create(next_id++, zone, position->first, position->second));
        }
    }
}
