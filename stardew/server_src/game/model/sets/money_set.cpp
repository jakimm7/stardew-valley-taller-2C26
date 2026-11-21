#include "money_set.h"

#include "../../player.h"
#include "../reward_context.h"

constexpr uint32_t SET_PENDING = 0;
constexpr uint32_t SET_COMPLETED = 1;

MoneySet::MoneySet(uint16_t gold): required(gold) {}

bool MoneySet::accept_gold(Player& player) {
    if (completed)
        return false;
    completed = player.spend_gold(required);
    return completed;
}

bool MoneySet::is_complete() const { return completed; }

void MoneySet::give_reward(RewardContext& context) { context.schedule_market_bonus(); }

std::string MoneySet::progress_text() const {
    const uint16_t donated = completed ? required : 0;
    return "Oro " + std::to_string(donated) + "/" + std::to_string(required);
}

std::vector<uint32_t> MoneySet::progress() const {
    if (completed)
        return {SET_COMPLETED};
    return {SET_PENDING};
}

void MoneySet::restore(const std::vector<uint32_t>& progress) {
    if (progress.empty())
        return;
    completed = progress[0] == SET_COMPLETED;
}