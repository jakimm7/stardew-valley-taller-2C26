#ifndef __ANIMAL_PRODUCT_SET_H__
#define __ANIMAL_PRODUCT_SET_H__

#include <cstdint>
#include <vector>

#include "item_set.h"

class AnimalProductSet: public ItemSet {
private:
    uint8_t reward_cows;
    uint8_t reward_chickens;
    uint16_t cow_price;
    uint16_t chicken_price;

public:
    AnimalProductSet(std::vector<ItemRequirement> req, uint8_t cows, uint8_t chickens,
                     uint16_t cow_price, uint16_t chicken_price);

    void give_reward(RewardContext&) override;
};

#endif
