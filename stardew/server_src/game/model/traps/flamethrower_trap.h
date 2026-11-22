#ifndef FLAMETHROWER_TRAP_H
#define FLAMETHROWER_TRAP_H

#include "../trap.h"

class FlamethrowerTrap: public Trap {
private:
    uint8_t direction;
    uint16_t range_tiles;

public:
    FlamethrowerTrap(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const TrapStats& stats,
                     int phase, uint8_t direction, uint16_t range_tiles);

    bool covers(uint16_t px, uint16_t py) const override;
    uint8_t kind() const override;
    EntityDTO to_entity_dto() const override;
};

#endif
