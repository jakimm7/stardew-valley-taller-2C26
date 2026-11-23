#ifndef __METAL_BUNDLE_H__
#define __METAL_BUNDLE_H__

#include <cstdint>
#include <vector>

#include "item_bundle.h"

class MetalBundle: public ItemBundle {
private:
    uint16_t reward_gold;

public:
    MetalBundle(std::vector<ItemRequirement> req, uint16_t gold);
    void give_reward(RewardContext&) override;
};

#endif
