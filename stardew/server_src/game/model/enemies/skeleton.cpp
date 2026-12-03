#include "skeleton.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Skeleton::Skeleton(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats):
        Enemy(id, MONSTER_SKELETON, zone, x, y, stats) {}
