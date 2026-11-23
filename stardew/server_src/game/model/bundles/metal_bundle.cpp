#include "metal_bundle.h"

#include "../reward_context.h"

MetalBundle::MetalBundle(std::vector<ItemRequirement> req, uint16_t gold):
        ItemBundle(req), reward_gold(gold) {}

void MetalBundle::give_reward(RewardContext& context) { context.give_gold_to_all(reward_gold); }
