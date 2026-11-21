#ifndef __METAL_SET_H__
#define __METAL_SET_H__

#include <cstdint>
#include <vector>

#include "item_set.h"

constexpr uint8_t COAL_REQUIRED_QUANTITY = 10;
constexpr uint8_t LAPISLAZULI_REQUIRED_QUANTITY = 7;
constexpr uint8_t SILVER_REQUIRED_QUANTITY = 5;
constexpr uint8_t GOLD_REQUIRED_QUANTITY = 3;
constexpr uint16_t METAL_SET_GOLD_REWARD = 500;

class MetalSet: public ItemSet {
private:
    uint16_t reward_gold;

public:
    MetalSet(std::vector<ItemRequirement> req, uint16_t gold);

    void give_reward(RewardContext&) override;
};

#endif
