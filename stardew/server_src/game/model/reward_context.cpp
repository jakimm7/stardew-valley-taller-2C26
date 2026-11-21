#include "reward_context.h"

RewardContext::RewardContext(std::map<uint16_t, Player>& players): players(players) {}

void RewardContext::give_gold_to_all(uint16_t amount) {
    for (auto& entry : players) {
        Player& player = entry.second;
        player.add_gold(amount);
    }
}
