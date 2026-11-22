#ifndef __GOLD_H__
#define __GOLD_H__

#include "../mineral.h"

class Gold: public Mineral {
public:
    Gold(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const MineralsConfig& cfg);

    uint16_t item_type() const override;
    uint8_t kind() const override;
};

#endif
