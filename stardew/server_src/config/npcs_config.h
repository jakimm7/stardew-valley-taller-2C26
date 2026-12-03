#ifndef NPCS_CONFIG_H
#define NPCS_CONFIG_H

#include <cstdint>

struct NpcPosition {
    uint16_t x;
    uint16_t y;
};

struct NpcsConfig {
    uint16_t interact_range;
    NpcPosition marnie;
    NpcPosition clint;
    NpcPosition pierre;
    NpcPosition robin;
};

#endif
