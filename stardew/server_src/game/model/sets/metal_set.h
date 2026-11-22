#ifndef __METAL_SET_H__
#define __METAL_SET_H__

#include <cstdint>
#include <vector>

#include "item_set.h"

class MetalSet: public ItemSet {
private:
    uint16_t reward_gold;

public:
    MetalSet(std::vector<ItemRequirement> req, uint16_t gold);

    void give_reward(RewardContext&) override;
};

#endif
