#ifndef __LAPISLAZULI_H__
#define __LAPISLAZULI_H__

#include "../mineral.h"

class Lapislazuli: public Mineral {
private:
    double break_chance;

public:
    Lapislazuli(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const MineralsConfig& cfg);

    uint16_t item_type() const override;
    uint8_t kind() const override;
    std::optional<Item> roll_drop(std::mt19937& rng) const override;
};

#endif
