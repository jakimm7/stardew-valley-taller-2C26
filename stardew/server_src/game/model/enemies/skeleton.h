#ifndef __SKELETON_H__
#define __SKELETON_H__

#include <cstdint>

#include "../enemy.h"

class Skeleton: public Enemy {
public:
    Skeleton(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats);
};

#endif
