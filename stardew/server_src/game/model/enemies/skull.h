#ifndef __SKULL_H__
#define __SKULL_H__

#include <cstdint>

#include "../enemy.h"

class Skull: public Enemy {
public:
    Skull(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats);
    bool is_killable() const override;
    uint16_t melee_damage() const override;
};

#endif
