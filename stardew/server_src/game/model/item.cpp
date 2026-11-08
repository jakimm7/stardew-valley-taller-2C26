#include "item.h"

#include "../../../common_src/protocol_constants.h"

#include "game_constants.h"

using namespace Protocol_constants;
using namespace GameConstants;

ItemCategory item_category(uint16_t type) {
    using enum ItemCategory;
    switch (type) {
        case ITEM_PICKAXE:
        case ITEM_WATERING_CAN:
        case ITEM_SHOVEL:
        case ITEM_SWORD:
            return TOOL;
        case ITEM_STRAWBERRY_SEED:
        case ITEM_SPRING_ONION_SEED:
        case ITEM_POTATO_SEED:
        case ITEM_PUMPKIN_SEED:
            return SEED;
        case ITEM_STRAWBERRY:
        case ITEM_SPRING_ONION:
        case ITEM_POTATO:
        case ITEM_PUMPKIN:
            return FOOD;
        default:
            return NONE;
    }
}

bool is_starter_item(uint16_t type) {
    switch (type) {
        case ITEM_PICKAXE:
        case ITEM_WATERING_CAN:
        case ITEM_SHOVEL:
        case ITEM_SWORD:
        case ITEM_BED:
            return true;
        default:
            return false;
    }
}

float quality_multiplier(uint8_t quality) {
    switch (quality) {
        case QUALITY_GOOD:
            return MULTIPLIER_GOOD;
        case QUALITY_EXCELLENT:
            return MULTIPLIER_EXCELLENT;
        case QUALITY_INCREDIBLE:
            return MULTIPLIER_INCREDIBLE;
        case QUALITY_PERFECT:
            return MULTIPLIER_PERFECT;
        default:
            return MULTIPLIER_BASE;
    }
}

std::optional<uint16_t> unit_sell_price(const Item& item, const PricesConfig& prices) {
    uint16_t base;
    switch (item.type) {
        case ITEM_STRAWBERRY:
            base = prices.strawberry;
            break;
        case ITEM_SPRING_ONION:
            base = prices.spring_onion;
            break;
        case ITEM_POTATO:
            base = prices.potato;
            break;
        case ITEM_PUMPKIN:
            base = prices.pumpkin;
            break;
        case ITEM_COAL:
            base = prices.coal;
            break;
        case ITEM_LAPISLAZULI:
            base = prices.lapislazuli;
            break;
        case ITEM_SILVER:
            base = prices.silver;
            break;
        case ITEM_GOLD_ORE:
            base = prices.gold;
            break;
        case ITEM_MILK:
            base = prices.milk;
            break;
        case ITEM_EGG:
            base = prices.egg;
            break;
        default:
            return std::nullopt;
    }
    return static_cast<uint16_t>(base * quality_multiplier(item.quality));
}
