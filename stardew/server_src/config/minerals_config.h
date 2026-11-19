#ifndef MINERALS_CONFIG_H
#define MINERALS_CONFIG_H

#include <cstdint>

struct MineralStats {
    uint16_t weight;
    uint16_t hits;
};

struct MineralsConfig {
    uint16_t rocks_per_level;
    uint16_t energy_per_hit;
    MineralStats coal;
    MineralStats lapislazuli;
    MineralStats silver;
    MineralStats gold;
    double lapislazuli_break_chance;
    double silver_orc_pack_chance;
    uint16_t orc_pack_min;
    uint16_t orc_pack_max;
    uint16_t gold_min_level;
};

#endif
