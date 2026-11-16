#include "vampire_male.h"

#include <cmath>

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

VampireMale::VampireMale(uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                         const EnemyStats& stats, float frenzy_multiplier):
        Vampire(id, MONSTER_VAMPIRE_MALE, zone, x, y, stats, frenzy_multiplier) {}

uint16_t VampireMale::melee_damage() const {
    const uint16_t base = Vampire::melee_damage();
    return frenzy ? static_cast<uint16_t>(std::lround(base * frenzy_multiplier)) : base;
}
