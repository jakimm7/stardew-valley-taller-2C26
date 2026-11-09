#ifndef ENEMIES_CONFIG_H
#define ENEMIES_CONFIG_H

#include <cstdint>

struct EnemyStats {
    uint16_t hp;
    uint16_t damage;
};

struct EnemiesConfig {
    uint16_t attack_range;
    uint16_t attack_cooldown_ticks;
    EnemyStats skeleton;
    EnemyStats orc;
    EnemyStats vampire_female;
    EnemyStats vampire_male;
    uint16_t skull_flame_damage;
};

#endif
