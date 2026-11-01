#ifndef PLAYER_CONFIG_H
#define PLAYER_CONFIG_H

#include <cstdint>
#include <vector>

struct BedPosition {
    uint16_t x;
    uint16_t y;
};

struct PlayerConfig {
    uint16_t initial_hp;
    uint16_t initial_energy;
    uint16_t min_initial_gold;
    uint16_t max_initial_gold;
    uint16_t spawn_x;
    uint16_t spawn_y;
    uint16_t zone_spawn_x;
    uint16_t zone_spawn_y;
    uint16_t player_step;
    uint16_t sword_damage;
    uint16_t bed_width;
    uint16_t bed_height;
    std::vector<BedPosition> beds;
};

#endif
