#include "skull.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Skull::Skull(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats):
        Enemy(id, MONSTER_SKULL, zone, x, y, stats) {}

bool Skull::is_killable() const { return false; }

uint16_t Skull::melee_damage() const { return 0; }
