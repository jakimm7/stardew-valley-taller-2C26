#ifndef __VAMPIRE_FEMALE_H__
#define __VAMPIRE_FEMALE_H__

#include <cstdint>

#include "vampire.h"

class VampireFemale: public Vampire {
private:
    float base_speed_factor;

public:
    VampireFemale(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const EnemyStats& stats,
                  float speed_factor, float frenzy_multiplier);

    float speed_factor() const override;
};

#endif
