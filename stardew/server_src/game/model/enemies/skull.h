#ifndef __SKULL_H__
#define __SKULL_H__

#include <cstdint>
#include <optional>
#include <random>

#include "../../../config/enemies_config.h"
#include "../enemy.h"

class Skull: public Enemy {
private:
    const SkullConfig& config;

public:
    Skull(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const SkullConfig& config);
    bool is_killable() const override;
    uint16_t melee_damage() const override;
    std::optional<Flame> try_shoot(uint16_t target_x, uint16_t target_y, uint16_t& next_flame_id,
                                   std::mt19937& rng) override;
    bool can_be_knocked_back() const override;  // en stand by: no retrocede
};

#endif
