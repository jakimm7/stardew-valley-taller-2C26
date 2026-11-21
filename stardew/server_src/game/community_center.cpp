#include "community_center.h"

#include <optional>

#include "../../common_src/protocol_constants.h"
#include "model/sets/animal_product_set.h"
#include "model/sets/item_set.h"
#include "model/sets/crop_set.h"
#include "model/sets/metal_set.h"
#include "model/sets/money_set.h"

using namespace Protocol_constants;

constexpr uint8_t EMPTY_DONATED = 0;

CommunityCenter::CommunityCenter(const CommunityCenterConfig& config, const PricesConfig& prices) {
    const MetalSetConfig& metals = config.metals;
    sets.push_back(std::make_unique<MetalSet>(
            std::vector<ItemRequirement>{{ITEM_COAL, QUALITY_BASE, metals.coal, EMPTY_DONATED},
                                         {ITEM_LAPISLAZULI, QUALITY_BASE, metals.lapislazuli, EMPTY_DONATED},
                                         {ITEM_SILVER, QUALITY_BASE, metals.silver, EMPTY_DONATED},
                                         {ITEM_GOLD_ORE, QUALITY_BASE, metals.gold, EMPTY_DONATED}},
            metals.reward_gold));

    const CropSetConfig& crops = config.crops;
    sets.push_back(std::make_unique<CropSet>(
            std::vector<ItemRequirement>{{ITEM_STRAWBERRY, QUALITY_INCREDIBLE, crops.strawberry, EMPTY_DONATED},
                                         {ITEM_SPRING_ONION, QUALITY_INCREDIBLE, crops.spring_onion, EMPTY_DONATED},
                                         {ITEM_POTATO, QUALITY_INCREDIBLE, crops.potato, EMPTY_DONATED},
                                         {ITEM_PUMPKIN, QUALITY_INCREDIBLE, crops.pumpkin, EMPTY_DONATED}},
            std::vector<uint16_t>{ITEM_STRAWBERRY_SEED, ITEM_SPRING_ONION_SEED, ITEM_POTATO_SEED, ITEM_PUMPKIN_SEED},
            crops.reward_seeds));

    const AnimalProductSetConfig& animal_products = config.animal_products;
    sets.push_back(std::make_unique<AnimalProductSet>(
            std::vector<ItemRequirement>{{ITEM_MILK, QUALITY_BASE, animal_products.milk, EMPTY_DONATED},
                                         {ITEM_EGG, QUALITY_BASE, animal_products.eggs, EMPTY_DONATED}},
            animal_products.reward_cows, animal_products.reward_chickens, prices.cow, prices.chicken));

    sets.push_back(std::make_unique<MoneySet>(config.money.gold));
}

DonationResult CommunityCenter::donate_item(Player& player, size_t slot, RewardContext& context) {
    std::optional<Item> item = player.get_item(slot); // copia xq lo voy a sacar del inventario

    if (!item) {
        return DonationResult{EMPTY_DONATED, false};
    }

    for (auto& set : sets) {
        if (set->is_complete()) {
            continue;
        }

        uint8_t accepted = set->accept_item(*item);
        if (accepted != EMPTY_DONATED) {
            player.remove_item(slot, accepted);

            bool completed_now = set->is_complete();
            if (completed_now)
                set->give_reward(context);

            return DonationResult{accepted, completed_now};
        }
    }
    return DonationResult{EMPTY_DONATED, false};

}

bool CommunityCenter::donate_gold(Player& player, RewardContext& context) {
    for (auto& set : sets) {
        if (set->accept_gold(player)) {
            set->give_reward(context);
            return true;
        }
    }
    return false;
}

bool CommunityCenter::is_complete() const {
    for (const auto& set : sets) {
        if (!set->is_complete()) {
            return false;
        }
    }
    return true;
}

std::string CommunityCenter::progress_text() const {
    std::string text;
    for (const auto& set : sets) {
        if (!text.empty()) {
            text += "\n";
        }
        text += set->progress_text();
    }
    return text;
}
