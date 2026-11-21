#include "community_center.h"

#include <optional>

#include "../../common_src/protocol_constants.h"
#include "model/sets/item_set.h"
#include "model/sets/crop_set.h"
#include "model/sets/metal_set.h"

using namespace Protocol_constants;

constexpr uint8_t EMPTY_DONATED = 0;

CommunityCenter::CommunityCenter() {
    sets.push_back(std::make_unique<MetalSet>(
            std::vector<ItemRequirement>{{ITEM_COAL, QUALITY_BASE, COAL_REQUIRED_QUANTITY, EMPTY_DONATED},
                                         {ITEM_LAPISLAZULI, QUALITY_BASE, LAPISLAZULI_REQUIRED_QUANTITY, EMPTY_DONATED},
                                         {ITEM_SILVER, QUALITY_BASE, SILVER_REQUIRED_QUANTITY, EMPTY_DONATED},
                                         {ITEM_GOLD_ORE, QUALITY_BASE, GOLD_REQUIRED_QUANTITY, EMPTY_DONATED}},
            METAL_SET_GOLD_REWARD));
    sets.push_back(std::make_unique<CropSet>(
            std::vector<ItemRequirement>{{ITEM_STRAWBERRY, QUALITY_INCREDIBLE, STRAWBERRY_REQUIRED_QUANTITY, EMPTY_DONATED},
                                         {ITEM_SPRING_ONION, QUALITY_INCREDIBLE, SPRING_ONION_REQUIRED_QUANTITY, EMPTY_DONATED},
                                         {ITEM_POTATO, QUALITY_INCREDIBLE, POTATO_REQUIRED_QUANTITY, EMPTY_DONATED},
                                         {ITEM_PUMPKIN, QUALITY_INCREDIBLE, PUMPKIN_REQUIRED_QUANTITY, EMPTY_DONATED}},
            std::vector<uint16_t>{ITEM_STRAWBERRY_SEED, ITEM_SPRING_ONION_SEED, ITEM_POTATO_SEED, ITEM_PUMPKIN_SEED},
            CROP_SET_SEED_REWARD));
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
