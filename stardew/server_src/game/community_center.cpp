#include "community_center.h"

#include <algorithm>
#include <optional>

#include "../../common_src/protocol_constants.h"
#include "model/sets/animal_product_set.h"
#include "model/sets/combat_set.h"
#include "model/sets/crop_set.h"
#include "model/sets/item_set.h"
#include "model/sets/metal_set.h"
#include "model/sets/money_set.h"

using namespace Protocol_constants;

CommunityCenter::CommunityCenter(const CommunityCenterConfig& config, const PricesConfig& prices) {
    const MetalSetConfig& metals = config.metals;
    sets.push_back(std::make_unique<MetalSet>(
            std::vector<ItemRequirement>{{ITEM_COAL, QUALITY_BASE, metals.coal},
                                         {ITEM_LAPISLAZULI, QUALITY_BASE, metals.lapislazuli},
                                         {ITEM_SILVER, QUALITY_BASE, metals.silver},
                                         {ITEM_GOLD_ORE, QUALITY_BASE, metals.gold}},
            metals.reward_gold));

    const CropSetConfig& crops = config.crops;
    sets.push_back(std::make_unique<CropSet>(
            std::vector<ItemRequirement>{
                    {ITEM_STRAWBERRY, QUALITY_INCREDIBLE, crops.strawberry},
                    {ITEM_SPRING_ONION, QUALITY_INCREDIBLE, crops.spring_onion},
                    {ITEM_POTATO, QUALITY_INCREDIBLE, crops.potato},
                    {ITEM_PUMPKIN, QUALITY_INCREDIBLE, crops.pumpkin}},
            std::vector<uint16_t>{ITEM_STRAWBERRY_SEED, ITEM_SPRING_ONION_SEED, ITEM_POTATO_SEED,
                                  ITEM_PUMPKIN_SEED},
            crops.reward_seeds));

    const AnimalProductSetConfig& animal_products = config.animal_products;
    sets.push_back(std::make_unique<AnimalProductSet>(
            std::vector<ItemRequirement>{{ITEM_MILK, QUALITY_BASE, animal_products.milk},
                                         {ITEM_EGG, QUALITY_BASE, animal_products.eggs}},
            animal_products.reward_cows, animal_products.reward_chickens, prices.cow,
            prices.chicken));

    sets.push_back(std::make_unique<MoneySet>(config.money.gold));
    sets.push_back(std::make_unique<CombatSet>(config.combat));
}

DonationResult CommunityCenter::donate_item(Player& player, size_t slot, RewardContext& context) {
    std::optional<Item> item = player.get_item(slot);  // copia xq lo voy a sacar del inventario

    if (!item) {
        return DonationResult{NOTHING_ACCEPTED, false};
    }

    for (auto& set: sets) {
        if (set->is_complete()) {
            continue;
        }

        uint8_t accepted = set->accept_item(*item);
        if (accepted != NOTHING_ACCEPTED) {
            player.remove_item(slot, accepted);

            bool completed_now = set->is_complete();
            if (completed_now)
                set->give_reward(context);

            return DonationResult{accepted, completed_now};
        }
    }
    return DonationResult{NOTHING_ACCEPTED, false};
}

bool CommunityCenter::donate_gold(Player& player, RewardContext& context) {
    for (auto& set: sets) {
        if (set->accept_gold(player)) {
            set->give_reward(context);
            return true;
        }
    }
    return false;
}

bool CommunityCenter::start_combat() {
    for (auto& set: sets) {
        if (set->start())
            return true;
    }
    return false;
}

bool CommunityCenter::claim(RewardContext& context) {
    for (auto& set: sets) {
        if (set->claim()) {
            set->give_reward(context);
            return true;
        }
    }
    return false;
}

std::optional<std::string> CommunityCenter::record_kill(const KillInfo& kill) {
    for (auto& set: sets) {
        if (std::optional<std::string> notice = set->record_kill(kill))
            return notice;
    }
    return std::nullopt;
}

std::optional<std::string> CommunityCenter::record_room_survived(uint16_t player_id) {
    for (auto& set: sets) {
        if (std::optional<std::string> notice = set->record_room_survived(player_id))
            return notice;
    }
    return std::nullopt;
}

bool CommunityCenter::force_complete(size_t index, RewardContext& context) {
    if (index >= sets.size() || sets[index]->is_complete())
        return false;
    sets[index]->force_complete();
    sets[index]->give_reward(context);
    return true;
}

bool CommunityCenter::force_complete_all(RewardContext& context) {
    bool any = false;
    for (size_t i = 0; i < sets.size(); i++) any |= force_complete(i, context);
    return any;
}

bool CommunityCenter::is_complete() const {
    for (const auto& set: sets) {
        if (!set->is_complete()) {
            return false;
        }
    }
    return true;
}

std::string CommunityCenter::progress_text() const {
    std::string text;
    for (const auto& set: sets) {
        if (!text.empty()) {
            text += "\n";
        }
        text += set->progress_text();
    }
    return text;
}

std::vector<std::vector<uint32_t>> CommunityCenter::progress() const {
    std::vector<std::vector<uint32_t>> saved;
    for (const auto& set: sets) saved.push_back(set->progress());
    return saved;
}

void CommunityCenter::restore(const std::vector<std::vector<uint32_t>>& progress) {
    const size_t count = std::min(progress.size(), sets.size());
    for (size_t i = 0; i < count; i++) sets[i]->restore(progress[i]);
}
