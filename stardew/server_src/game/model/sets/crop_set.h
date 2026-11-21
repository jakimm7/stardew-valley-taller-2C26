#ifndef __CROP_SET_H__
#define __CROP_SET_H__

#include <cstdint>
#include <vector>

#include "item_set.h"

constexpr uint8_t STRAWBERRY_REQUIRED_QUANTITY = 3;
constexpr uint8_t SPRING_ONION_REQUIRED_QUANTITY = 3;
constexpr uint8_t POTATO_REQUIRED_QUANTITY = 3;
constexpr uint8_t PUMPKIN_REQUIRED_QUANTITY = 3;
constexpr uint8_t CROP_SET_SEED_REWARD = 5;

class CropSet: public ItemSet {
private:
    std::vector<uint16_t> reward_seed_types;
    uint8_t reward_seeds;

public:
    CropSet(std::vector<ItemRequirement> req, std::vector<uint16_t> seed_types, uint8_t seeds);

    void give_reward(RewardContext&) override;
};

#endif
