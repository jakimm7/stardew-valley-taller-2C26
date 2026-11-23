#ifndef __CROP_BUNDLE_H__
#define __CROP_BUNDLE_H__

#include <cstdint>
#include <vector>

#include "item_bundle.h"

class CropBundle: public ItemBundle {
private:
    std::vector<uint16_t> reward_seed_types;
    uint8_t reward_seeds;

protected:
    std::string name() const override;
    std::string reward_text() const override;

public:
    CropBundle(std::vector<ItemRequirement> req, std::vector<uint16_t> seed_types, uint8_t seeds);

    void give_reward(RewardContext&) override;
};

#endif
