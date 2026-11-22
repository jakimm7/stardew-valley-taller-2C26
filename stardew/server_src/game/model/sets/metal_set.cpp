#include "metal_set.h"

#include "../reward_context.h"

MetalSet::MetalSet(std::vector<ItemRequirement> req, uint16_t gold):
        ItemSet(req), reward_gold(gold) {}

void MetalSet::give_reward(RewardContext& context) { context.give_gold_to_all(reward_gold); }
