#include "level_spawner.h"

#include <algorithm>

#include "../../common_src/map_constants.h"
#include "model/enemies/orc.h"
#include "model/enemies/skeleton.h"
#include "model/enemies/skull.h"
#include "model/enemies/vampire_female.h"
#include "model/enemies/vampire_male.h"

using namespace MapConstants;

namespace {
constexpr int MAX_TILE_TRIES = 100;
}

LevelSpawner::LevelSpawner(const EnemiesConfig& cfg): config(cfg) {
    rules.push_back(
            {cfg.spawn.skeleton,
             [&cfg](uint16_t& next_id, uint8_t zone, uint16_t x, uint16_t y, auto& enemies) {
                 enemies.push_back(std::make_unique<Skeleton>(next_id++, zone, x, y, cfg.skeleton));
             }});
    rules.push_back({cfg.spawn.vampires, [&cfg](uint16_t& next_id, uint8_t zone, uint16_t x,
                                                uint16_t y, auto& enemies) {
                         auto female = std::make_unique<VampireFemale>(
                                 next_id++, zone, x, y, cfg.vampire_female,
                                 cfg.vampire_female_speed_factor, cfg.vampire_frenzy_multiplier);
                         auto male = std::make_unique<VampireMale>(next_id++, zone, x, y,
                                                                   cfg.vampire_male,
                                                                   cfg.vampire_frenzy_multiplier);
                         female->pair_with(*male);
                         enemies.push_back(std::move(female));
                         enemies.push_back(std::move(male));
                     }});
}

bool LevelSpawner::is_safe(int tile_x, int tile_y,
                           const std::vector<std::pair<int, int>>& safe) const {
    const int radius = config.spawn.safe_radius;
    return std::any_of(safe.begin(), safe.end(), [&](const std::pair<int, int>& entrance) {
        const int dx = tile_x - entrance.first;
        const int dy = tile_y - entrance.second;
        return dx * dx + dy * dy <= radius * radius;
    });
}

std::optional<std::pair<uint16_t, uint16_t>> LevelSpawner::random_free_position(
        const Zone& level, std::mt19937& rng, const std::vector<std::pair<int, int>>& safe) const {
    std::uniform_int_distribution<int> col(0, level.get_cols() - 1);
    std::uniform_int_distribution<int> row(0, level.get_rows() - 1);
    for (int i = 0; i < MAX_TILE_TRIES; i++) {
        const int tile_x = col(rng);
        const int tile_y = row(rng);
        if (level.is_walkable(tile_x, tile_y) && !is_safe(tile_x, tile_y, safe))
            return std::make_pair(std::min<int>(tile_x * TILE_SIZE, MAX_POS_X),
                                  std::min<int>(tile_y * TILE_SIZE, MAX_POS_Y));
    }
    return std::nullopt;
}

void LevelSpawner::populate(const Zone& level, uint8_t zone, int depth, uint16_t& next_id,
                            std::mt19937& rng, std::vector<std::unique_ptr<Enemy>>& enemies,
                            const std::vector<std::pair<int, int>>& safe) const {
    for (const SpawnRule& rule: rules) {
        const int amount = rule.count.base + rule.count.per_level * depth;
        for (int i = 0; i < amount; i++) {
            if (auto position = random_free_position(level, rng, safe))
                rule.create(next_id, zone, position->first, position->second, enemies);
        }
    }

    const int packs = config.spawn.orc_packs.base + config.spawn.orc_packs.per_level * depth;
    for (int i = 0; i < packs; i++) {
        if (auto position = random_free_position(level, rng, safe))
            spawn_orc_pack(level, zone, position->first / TILE_SIZE, position->second / TILE_SIZE,
                           roll_orc_pack_size(rng), next_id, rng, enemies, safe);
    }

    std::bernoulli_distribution has_skull(config.skull.spawn_chance);
    if (has_skull(rng)) {
        if (auto position = random_free_position(level, rng, safe))
            enemies.push_back(std::make_unique<Skull>(next_id++, zone, position->first,
                                                      position->second, config.skull));
    }
}

int LevelSpawner::roll_orc_pack_size(std::mt19937& rng) const {
    std::uniform_int_distribution<int> size(config.orc_pack_min, config.orc_pack_max);
    return size(rng);
}

void LevelSpawner::spawn_orc_pack(const Zone& level, uint8_t zone, int tile_x, int tile_y,
                                  int count, uint16_t& next_id, std::mt19937& rng,
                                  std::vector<std::unique_ptr<Enemy>>& enemies,
                                  const std::vector<std::pair<int, int>>& safe) const {
    const int radius = config.orc_pack_radius;
    std::vector<std::pair<int, int>> tiles;
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (level.is_walkable(tile_x + dx, tile_y + dy) &&
                !is_safe(tile_x + dx, tile_y + dy, safe))
                tiles.emplace_back(tile_x + dx, tile_y + dy);
        }
    }
    if (tiles.empty()) {
        if (is_safe(tile_x, tile_y, safe))
            return;
        tiles.emplace_back(tile_x, tile_y);
    }
    std::shuffle(tiles.begin(), tiles.end(), rng);
    const uint16_t group = next_id;
    for (int i = 0; i < count; i++) {
        const auto [x, y] = tiles[i % tiles.size()];
        auto orc = std::make_unique<Orc>(
                next_id++, zone, static_cast<uint16_t>(std::min<int>(x * TILE_SIZE, MAX_POS_X)),
                static_cast<uint16_t>(std::min<int>(y * TILE_SIZE, MAX_POS_Y)), config.orc,
                config.orc_silver_drop_chance);
        orc->join_group(group);
        enemies.push_back(std::move(orc));
    }
}
