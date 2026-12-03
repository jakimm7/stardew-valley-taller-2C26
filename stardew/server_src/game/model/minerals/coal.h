#ifndef __COAL_H__
#define __COAL_H__

#include "../mineral.h"

class Coal: public Mineral {
public:
    Coal(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const MineralsConfig& cfg);

    uint16_t item_type() const override;
    uint8_t kind() const override;
};

#endif
