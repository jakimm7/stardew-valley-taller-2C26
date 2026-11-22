#include "animal_product_set.h"

#include "../../../../common_src/protocol_constants.h"
#include "../reward_context.h"

using namespace Protocol_constants;

AnimalProductSet::AnimalProductSet(std::vector<ItemRequirement> req, uint8_t cows, uint8_t chickens,
                                   uint16_t cow_price, uint16_t chicken_price):
        ItemSet(req),
        reward_cows(cows),
        reward_chickens(chickens),
        cow_price(cow_price),
        chicken_price(chicken_price) {}

void AnimalProductSet::give_reward(RewardContext& context) {
    context.give_animals_to_all(ANIMAL_COW, reward_cows, cow_price);
    context.give_animals_to_all(ANIMAL_CHICKEN, reward_chickens, chicken_price);
}
