#ifndef PLAYER_CONFIG_H
#define PLAYER_CONFIG_H

#include <cstdint>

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
    uint16_t sword_range;
    uint16_t sword_hp_cost;  // vida que pierde el jugador con cada espadazo
    uint16_t sword_energy_cost;
    uint16_t shovel_energy_cost;
    uint16_t watering_energy_cost;
    uint16_t talking_npc_energy_cost;
    uint16_t loot_pickup_range;
};

#endif
