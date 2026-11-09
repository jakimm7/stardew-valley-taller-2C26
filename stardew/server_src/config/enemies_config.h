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
    double gold_drop_chance;
    uint16_t min_gold_drop;
    uint16_t max_gold_drop;
    EnemyStats skeleton;
    EnemyStats orc;
    double orc_silver_drop_chance;
    EnemyStats vampire_female;
    EnemyStats vampire_male;
    uint16_t skull_flame_damage;
};

#endif
