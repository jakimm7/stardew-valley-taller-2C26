#include "money_bundle.h"

#include "../../../../common_src/protocol_constants.h"
#include "../../player.h"
#include "../reward_context.h"

using namespace Protocol_constants;

namespace {
const std::string NAME = "Dinero";
const std::string GOLD_LABEL = "Oro";
const std::string DISCOUNT_REWARD = "Al día siguiente: mercado -";
const std::string SELL_REWARD = "% y venta x";
}  // namespace

MoneyBundle::MoneyBundle(uint16_t gold, uint8_t market_discount_percent, uint8_t sell_multiplier):
        required(gold),
        market_discount_percent(market_discount_percent),
        sell_multiplier(sell_multiplier) {}

bool MoneyBundle::accept_gold(Player& player) {
    if (completed)
        return false;
    completed = player.spend_gold(required);
    return completed;
}

void MoneyBundle::force_complete() {
    completed = true;
}

bool MoneyBundle::is_complete() const { return completed; }

void MoneyBundle::give_reward(RewardContext& context) { context.schedule_market_bonus(); }

std::string MoneyBundle::name() const { return NAME; }

std::string MoneyBundle::reward_text() const {
    return DISCOUNT_REWARD + std::to_string(market_discount_percent) + SELL_REWARD +
           std::to_string(sell_multiplier);
}

std::vector<BundleEntryDTO> MoneyBundle::entries() const {
    return {BundleEntryDTO{.item_id = ITEM_NONE,
                           .min_quality = QUALITY_BASE,
                           .label = GOLD_LABEL,
                           .donated = completed ? required : uint16_t{0},
                           .required = required}};
}

std::vector<uint32_t> MoneyBundle::progress() const {
    if (completed)
        return {BUNDLE_COMPLETED};
    return {BUNDLE_PENDING};
}

void MoneyBundle::restore(const std::vector<uint32_t>& progress) {
    if (progress.empty())
        return;
    completed = progress[0] == BUNDLE_COMPLETED;
}