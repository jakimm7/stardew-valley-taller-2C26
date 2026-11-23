#include "metal_bundle.h"

#include "../reward_context.h"

namespace {
const std::string NAME = "Metales";
const std::string GOLD_REWARD = " de oro";
}  // namespace

MetalBundle::MetalBundle(std::vector<ItemRequirement> req, uint16_t gold):
        ItemBundle(req), reward_gold(gold) {}

void MetalBundle::give_reward(RewardContext& context) { context.give_gold_to_all(reward_gold); }

std::string MetalBundle::name() const { return NAME; }

std::string MetalBundle::reward_text() const { return std::to_string(reward_gold) + GOLD_REWARD; }
