#include "reward_context.h"

#include <algorithm>

RewardContext::RewardContext(std::map<uint16_t, Player>& players, AnimalFarm& animals,
                             MarketModifiers& market, std::mt19937& rng):
        players(players), animals(animals), market(market), rng(rng) {}

void RewardContext::give_gold_to_all(uint16_t amount) {
    for (auto& entry: players) {
        Player& player = entry.second;
        player.add_gold(amount);
    }
}

void RewardContext::give_items_to_all(uint16_t type, uint8_t quality, uint8_t quantity) {
    for (auto& entry: players) {
        Player& player = entry.second;
        uint8_t leftover = player.add_item(type, quality, quantity);

        if (leftover > 0) {
            drops.push_back(PendingDrop{
                    .zone = player.get_zone(),
                    .pos_x = player.get_x(),
                    .pos_y = player.get_y(),
                    .item = Item{.type = type, .quality = quality, .quantity = leftover}});
        }
    }
}

void RewardContext::give_animals_to_all(uint8_t kind, uint16_t quantity, uint16_t price) {
    for (auto& entry: players) {
        Player& player = entry.second;
        uint16_t added = animals.buy(kind, quantity, rng);
        uint16_t missing = quantity - added;

        if (missing > 0) {  // si no entran más animales, le doy el equivalente en oro
            player.add_gold(static_cast<uint16_t>(
                    std::min<uint32_t>(static_cast<uint32_t>(missing) * price, UINT16_MAX)));
        }
    }
}

void RewardContext::boost_stats_to_all(uint8_t percent) {
    for (auto& entry: players) {
        Player& player = entry.second;
        player.boost_max_stats(percent);
    }
}

void RewardContext::schedule_market_bonus() { market.schedule(); }

const std::vector<PendingDrop>& RewardContext::get_drops() const { return this->drops; }
