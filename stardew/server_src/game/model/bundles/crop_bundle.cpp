#include "crop_bundle.h"

#include "../../../../common_src/protocol_constants.h"
#include "../reward_context.h"

using namespace Protocol_constants;

namespace {
const std::string NAME = "Cultivos";
const std::string SEEDS_REWARD = " semillas de cada cultivo";
}  // namespace

CropBundle::CropBundle(std::vector<ItemRequirement> req, std::vector<uint16_t> seed_types,
                       uint8_t seeds):
        ItemBundle(req), reward_seed_types(seed_types), reward_seeds(seeds) {}

void CropBundle::give_reward(RewardContext& context) {
    for (uint16_t seed: reward_seed_types) {
        context.give_items_to_all(seed, QUALITY_BASE, reward_seeds);
    }
}

std::string CropBundle::name() const { return NAME; }

std::string CropBundle::reward_text() const { return std::to_string(reward_seeds) + SEEDS_REWARD; }
