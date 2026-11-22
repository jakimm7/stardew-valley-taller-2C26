#ifndef SPIKE_TRAP_H
#define SPIKE_TRAP_H

#include "../trap.h"

class SpikeTrap: public Trap {
public:
    SpikeTrap(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const TrapStats& stats, int phase);

    bool covers(uint16_t px, uint16_t py) const override;
    uint8_t kind() const override;
};

#endif
