#ifndef __VAMPIRE_MALE_H__
#define __VAMPIRE_MALE_H__

#include <cstdint>

#include "vampire.h"

class VampireMale: public Vampire {
public:
    VampireMale(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats,
                float frenzy_multiplier);

    uint16_t melee_damage() const override;
};

#endif
