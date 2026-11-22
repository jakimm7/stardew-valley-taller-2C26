#ifndef TRAPS_CONFIG_H
#define TRAPS_CONFIG_H

#include <cstdint>

#include "enemies_config.h"

struct TrapStats {
    SpawnCount count;
    uint16_t damage;
    int period_ticks;
    int active_ticks;
};

struct TrapsConfig {
    TrapStats spikes;
    TrapStats flamethrower;
    uint16_t flamethrower_range_tiles;
};

#endif
