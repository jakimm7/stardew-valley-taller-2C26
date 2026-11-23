#ifndef __ANIMAL_PRODUCT_BUNDLE_H__
#define __ANIMAL_PRODUCT_BUNDLE_H__

#include <cstdint>
#include <vector>

#include "item_bundle.h"

class AnimalProductBundle: public ItemBundle {
private:
    uint8_t reward_cows;
    uint8_t reward_chickens;
    uint16_t cow_price;
    uint16_t chicken_price;

protected:
    std::string name() const override;
    std::string reward_text() const override;

public:
    AnimalProductBundle(std::vector<ItemRequirement> req, uint8_t cows, uint8_t chickens,
                        uint16_t cow_price, uint16_t chicken_price);

    void give_reward(RewardContext&) override;
};

#endif
