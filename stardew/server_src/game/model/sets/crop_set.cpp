#include "crop_set.h"

#include "../../../../common_src/protocol_constants.h"
#include "../reward_context.h"

using namespace Protocol_constants;

CropSet::CropSet(std::vector<ItemRequirement> req, std::vector<uint16_t> seed_types,
                 uint8_t seeds):
        ItemSet(req), reward_seed_types(seed_types), reward_seeds(seeds) {}

void CropSet::give_reward(RewardContext& context) {
    for (uint16_t seed: reward_seed_types) {
        context.give_items_to_all(seed, QUALITY_BASE, reward_seeds);
    }
}
