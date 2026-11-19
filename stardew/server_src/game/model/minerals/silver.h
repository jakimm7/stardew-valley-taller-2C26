#ifndef __SILVER_H__
#define __SILVER_H__

#include "../mineral.h"

class Silver: public Mineral {
private:
    double orc_pack_chance;

public:
    Silver(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const MineralsConfig& cfg);

    uint16_t item_type() const override;
    uint8_t kind() const override;
    bool summons_orc_pack(std::mt19937& rng) const override;
};

#endif
