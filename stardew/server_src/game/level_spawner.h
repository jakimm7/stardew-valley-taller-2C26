#ifndef LEVEL_SPAWNER_H
#define LEVEL_SPAWNER_H

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "../../common_src/zone.h"
#include "../config/enemies_config.h"
#include "model/enemy.h"

class LevelSpawner {
private:
    using EnemyFactory = std::function<void(uint16_t& next_id, uint8_t zone, uint16_t x, uint16_t y,
                                            std::vector<std::unique_ptr<Enemy>>& enemies)>;

    struct SpawnRule {
        SpawnCount count;
        EnemyFactory create;
    };

    const EnemiesConfig& config;
    std::vector<SpawnRule> rules;

    std::optional<std::pair<uint16_t, uint16_t>> random_free_position(
            const Zone& level, std::mt19937& rng,
            const std::vector<std::pair<int, int>>& safe) const;
    bool is_safe(int tile_x, int tile_y, const std::vector<std::pair<int, int>>& safe) const;

public:
    explicit LevelSpawner(const EnemiesConfig& cfg);

    int roll_orc_pack_size(std::mt19937& rng) const;

    void populate(const Zone& level, uint8_t zone, int depth, uint16_t& next_id, std::mt19937& rng,
                  std::vector<std::unique_ptr<Enemy>>& enemies,
                  const std::vector<std::pair<int, int>>& safe = {}) const;
    // `count` orcos en baldosas caminables a `orc_pack_radius` baldosas o menos de (tile_x,
    // tile_y).
    void spawn_orc_pack(const Zone& level, uint8_t zone, int tile_x, int tile_y, int count,
                        uint16_t& next_id, std::mt19937& rng,
                        std::vector<std::unique_ptr<Enemy>>& enemies,
                        const std::vector<std::pair<int, int>>& safe = {}) const;
};

#endif
