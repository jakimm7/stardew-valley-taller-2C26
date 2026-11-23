#ifndef ROCK_SPAWNER_H
#define ROCK_SPAWNER_H

#include <cstdint>
#include <memory>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include "../../common_src/zone.h"
#include "../config/minerals_config.h"
#include "model/mineral.h"

class RockSpawner {
private:
    const MineralsConfig& config;

public:
    explicit RockSpawner(const MineralsConfig& config);

    // Escaleras, warps, entidades del mapa o el spawn del nivel: ahi no va nada al azar.
    static bool is_reserved(const Zone& level, int tile_x, int tile_y);

    // `depth` empieza en 0 (nivel 1 de la mina). Las piedras van en baldosas caminables libres,
    // nunca sobre escaleras, warps, el spawn del nivel ni las baldosas `blocked` (loot en el piso).
    void populate(const Zone& level, uint8_t zone, int depth, uint16_t& next_id, std::mt19937& rng,
                  std::vector<std::unique_ptr<Mineral>>& rocks,
                  const std::set<std::pair<int, int>>& blocked = {}) const;
};

#endif
