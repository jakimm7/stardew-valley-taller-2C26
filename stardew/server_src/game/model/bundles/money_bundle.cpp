#include "money_bundle.h"

#include "../../player.h"
#include "../reward_context.h"


MoneyBundle::MoneyBundle(uint16_t gold): required(gold) {}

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

std::string MoneyBundle::progress_text() const {
    const uint16_t donated = completed ? required : 0;
    return "Oro " + std::to_string(donated) + "/" + std::to_string(required);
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