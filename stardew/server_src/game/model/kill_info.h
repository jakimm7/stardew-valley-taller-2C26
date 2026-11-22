#ifndef KILL_INFO_H
#define KILL_INFO_H

#include <cstdint>

struct KillInfo {
    uint16_t player_id;
    uint8_t kind;
    uint16_t enemy_id;
    uint16_t group_id;
    uint8_t depth;
};

#endif
