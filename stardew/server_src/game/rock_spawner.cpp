#include "rock_spawner.h"

#include <algorithm>
#include <set>
#include <utility>

#include "../../common_src/map_constants.h"

using namespace MapConstants;

namespace {
constexpr int MAX_TILE_TRIES = 50;
}

RockSpawner::RockSpawner(const MineralsConfig& config): config(config) {}

bool RockSpawner::is_reserved(const Zone& level, int tile_x, int tile_y) {
    const auto& entities = level.get_entities();
    if (std::any_of(entities.begin(), entities.end(),
                    [&](const EntityPlacement& e) { return e.covers(tile_x, tile_y); }))
        return true;
    const auto& warps = level.get_warps();
    if (std::any_of(warps.begin(), warps.end(),
                    [&](const Warp& w) { return w.x == tile_x && w.y == tile_y; }))
        return true;
    // Escaleras por defecto cuando el nivel no las trae (ver GameWorld::take_warp)
    const int center_x = level.get_cols() / 2;
    const int center_y = level.get_rows() / 2;
    if (tile_x == center_x && (tile_y == center_y || tile_y == center_y - 1))
        return true;
    return tile_x == level.get_spawn_x() && tile_y == level.get_spawn_y();
}

void RockSpawner::populate(const Zone& level, uint8_t zone, int depth, uint16_t& next_id,
                           std::mt19937& rng, std::vector<std::unique_ptr<Mineral>>& rocks,
                           const std::set<std::pair<int, int>>& blocked) const {
    std::uniform_int_distribution<int> col(0, level.get_cols() - 1);
    std::uniform_int_distribution<int> row(0, level.get_rows() - 1);
    std::set<std::pair<int, int>> used;
    for (int i = 0; i < config.rocks_per_level; i++) {
        for (int tries = 0; tries < MAX_TILE_TRIES; tries++) {
            const int tile_x = col(rng);
            const int tile_y = row(rng);
            if (!level.is_walkable(tile_x, tile_y) || is_reserved(level, tile_x, tile_y) ||
                blocked.contains({tile_x, tile_y}) || !used.insert({tile_x, tile_y}).second)
                continue;
            rocks.push_back(make_random_mineral(
                    next_id++, zone, static_cast<uint16_t>(tile_x * TILE_SIZE),
                    static_cast<uint16_t>(tile_y * TILE_SIZE), depth + 1, config, rng));
            break;
        }
    }
}
