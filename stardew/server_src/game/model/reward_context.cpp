#include "reward_context.h"

RewardContext::RewardContext(std::map<uint16_t, Player>& players): players(players) {}

void RewardContext::give_gold_to_all(uint16_t amount) {
    for (auto& entry : players) {
        Player& player = entry.second;
        player.add_gold(amount);
    }
}

void RewardContext::give_items_to_all(uint16_t type, uint8_t quality, uint8_t quantity) {
    for (auto& entry : players) {
        Player& player = entry.second;
        uint8_t leftover = player.add_item(type, quality, quantity);

        if (leftover > 0) {
            drops.push_back(PendingDrop{.zone = player.get_zone(), .pos_x = player.get_x(), .pos_y = player.get_y(),
                         .item = Item{.type = type, .quality = quality, .quantity = leftover}});
        }

    }
}

const std::vector<PendingDrop>& RewardContext::get_drops() const {
    return this->drops;
}
