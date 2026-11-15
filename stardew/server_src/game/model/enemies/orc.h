#ifndef __ORC_H__
#define __ORC_H__

#include <cstdint>
#include <optional>
#include <random>

#include "../enemy.h"

class Orc: public Enemy {
private:
    double silver_drop_chance;

public:
    Orc(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats,
        double silver_drop_chance);

    std::optional<Item> roll_drop(std::mt19937& rng) const override;
};

#endif
