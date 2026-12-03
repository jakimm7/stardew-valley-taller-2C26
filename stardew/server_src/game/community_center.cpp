#include "community_center.h"

#include <algorithm>
#include <optional>

#include "../../common_src/protocol_constants.h"
#include "model/bundles/animal_product_bundle.h"
#include "model/bundles/combat_bundle.h"
#include "model/bundles/crop_bundle.h"
#include "model/bundles/item_bundle.h"
#include "model/bundles/metal_bundle.h"
#include "model/bundles/money_bundle.h"

using namespace Protocol_constants;

CommunityCenter::CommunityCenter(const CommunityCenterConfig& config, const PricesConfig& prices) {
    const MetalBundleConfig& metals = config.metals;
    bundles.push_back(std::make_unique<MetalBundle>(
            std::vector<ItemRequirement>{{ITEM_COAL, QUALITY_BASE, metals.coal},
                                         {ITEM_LAPISLAZULI, QUALITY_BASE, metals.lapislazuli},
                                         {ITEM_SILVER, QUALITY_BASE, metals.silver},
                                         {ITEM_GOLD_ORE, QUALITY_BASE, metals.gold}},
            metals.reward_gold));

    const CropBundleConfig& crops = config.crops;
    bundles.push_back(std::make_unique<CropBundle>(
            std::vector<ItemRequirement>{
                    {ITEM_STRAWBERRY, QUALITY_INCREDIBLE, crops.strawberry},
                    {ITEM_SPRING_ONION, QUALITY_INCREDIBLE, crops.spring_onion},
                    {ITEM_POTATO, QUALITY_INCREDIBLE, crops.potato},
                    {ITEM_PUMPKIN, QUALITY_INCREDIBLE, crops.pumpkin}},
            std::vector<uint16_t>{ITEM_STRAWBERRY_SEED, ITEM_SPRING_ONION_SEED, ITEM_POTATO_SEED,
                                  ITEM_PUMPKIN_SEED},
            crops.reward_seeds));

    const AnimalProductBundleConfig& animal_products = config.animal_products;
    bundles.push_back(std::make_unique<AnimalProductBundle>(
            std::vector<ItemRequirement>{{ITEM_MILK, QUALITY_BASE, animal_products.milk},
                                         {ITEM_EGG, QUALITY_BASE, animal_products.eggs}},
            animal_products.reward_cows, animal_products.reward_chickens, prices.cow,
            prices.chicken));

    bundles.push_back(std::make_unique<MoneyBundle>(
            config.money.gold, config.money.market_discount_percent, config.money.sell_multiplier));
    bundles.push_back(std::make_unique<CombatBundle>(config.combat));
}

DonationResult CommunityCenter::donate_item(Player& player, size_t slot, RewardContext& context) {
    std::optional<Item> item = player.get_item(slot);  // copia xq lo voy a sacar del inventario

    if (!item) {
        return DonationResult{NOTHING_ACCEPTED, false};
    }

    for (auto& bundle: bundles) {
        if (bundle->is_complete()) {
            continue;
        }

        uint8_t accepted = bundle->accept_item(*item);
        if (accepted != NOTHING_ACCEPTED) {
            player.remove_item(slot, accepted);

            bool completed_now = bundle->is_complete();
            if (completed_now)
                bundle->give_reward(context);

            return DonationResult{accepted, completed_now};
        }
    }
    return DonationResult{NOTHING_ACCEPTED, false};
}

bool CommunityCenter::donate_gold(Player& player, RewardContext& context) {
    for (auto& bundle: bundles) {
        if (bundle->accept_gold(player)) {
            bundle->give_reward(context);
            return true;
        }
    }
    return false;
}

bool CommunityCenter::start_combat() {
    for (auto& bundle: bundles) {
        if (bundle->start())
            return true;
    }
    return false;
}

bool CommunityCenter::claim(RewardContext& context) {
    for (auto& bundle: bundles) {
        if (bundle->claim()) {
            bundle->give_reward(context);
            return true;
        }
    }
    return false;
}

std::optional<std::string> CommunityCenter::record_kill(const KillInfo& kill) {
    for (auto& bundle: bundles) {
        if (std::optional<std::string> notice = bundle->record_kill(kill))
            return notice;
    }
    return std::nullopt;
}

std::optional<std::string> CommunityCenter::record_room_survived(uint16_t player_id) {
    for (auto& bundle: bundles) {
        if (std::optional<std::string> notice = bundle->record_room_survived(player_id))
            return notice;
    }
    return std::nullopt;
}

bool CommunityCenter::force_complete(size_t index, RewardContext& context) {
    if (index >= bundles.size() || bundles[index]->is_complete())
        return false;
    bundles[index]->force_complete();
    bundles[index]->give_reward(context);
    return true;
}

bool CommunityCenter::force_complete_all(RewardContext& context) {
    bool any = false;
    for (size_t i = 0; i < bundles.size(); i++) any |= force_complete(i, context);
    return any;
}

bool CommunityCenter::is_complete() const {
    for (const auto& bundle: bundles) {
        if (!bundle->is_complete()) {
            return false;
        }
    }
    return true;
}

std::vector<BundleDTO> CommunityCenter::to_dto() const {
    std::vector<BundleDTO> dtos;
    for (const auto& bundle: bundles) dtos.push_back(bundle->to_dto());
    return dtos;
}

std::vector<std::vector<uint32_t>> CommunityCenter::progress() const {
    std::vector<std::vector<uint32_t>> saved;
    for (const auto& bundle: bundles) saved.push_back(bundle->progress());
    return saved;
}

void CommunityCenter::restore(const std::vector<std::vector<uint32_t>>& progress) {
    const size_t count = std::min(progress.size(), bundles.size());
    for (size_t i = 0; i < count; i++) bundles[i]->restore(progress[i]);
}
