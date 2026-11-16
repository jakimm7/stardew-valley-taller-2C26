#include "vampire_female.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

VampireFemale::VampireFemale(uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                             const EnemyStats& stats, float speed_factor,
                             float frenzy_multiplier):
        Vampire(id, MONSTER_VAMPIRE_FEMALE, zone, x, y, stats, frenzy_multiplier),
        base_speed_factor(speed_factor) {}

float VampireFemale::speed_factor() const {
    return frenzy ? base_speed_factor * frenzy_multiplier : base_speed_factor;
}
