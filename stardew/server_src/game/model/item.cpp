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

std::string quality_name(uint8_t quality) {
    switch (quality) {
        case QUALITY_GOOD:
            return "buena";
        case QUALITY_EXCELLENT:
            return "excelente";
        case QUALITY_INCREDIBLE:
            return "increible";
        case QUALITY_PERFECT:
            return "perfecta";
        default:
            return "";
    }
}

float quality_multiplier(uint8_t quality, const PricesConfig& prices) {
    if (quality >= prices.quality_multipliers.size())
        return prices.quality_multipliers[QUALITY_BASE];
    return prices.quality_multipliers[quality];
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
    return static_cast<uint16_t>(base * quality_multiplier(item.quality, prices));
}

namespace {
struct ItemName {
    uint16_t type;
    const char* name;
};

constexpr ItemName ITEM_NAMES[] = {
        {ITEM_PICKAXE, "pico"},
        {ITEM_WATERING_CAN, "regadera"},
        {ITEM_SHOVEL, "pala"},
        {ITEM_SWORD, "espada"},
        {ITEM_BED, "cama"},
        {ITEM_CHEST, "cofre"},
        {ITEM_STRAWBERRY_SEED, "semilla_frutilla"},
        {ITEM_SPRING_ONION_SEED, "semilla_cebolla"},
        {ITEM_POTATO_SEED, "semilla_papa"},
        {ITEM_PUMPKIN_SEED, "semilla_calabaza"},
        {ITEM_STRAWBERRY, "frutilla"},
        {ITEM_SPRING_ONION, "cebolla"},
        {ITEM_POTATO, "papa"},
        {ITEM_PUMPKIN, "calabaza"},
        {ITEM_COAL, "carbon"},
        {ITEM_LAPISLAZULI, "lapislazuli"},
        {ITEM_SILVER, "plata"},
        {ITEM_GOLD_ORE, "oro"},
        {ITEM_MILK, "leche"},
        {ITEM_EGG, "huevo"},
        {ITEM_TABLE, "mesa"},
        {ITEM_CHAIR, "silla"},
        {ITEM_LAMP, "lampara"},
        {ITEM_PLANT, "planta"},
        {ITEM_RUG, "alfombra"},
        {ITEM_SOFA, "sofa"},
        {ITEM_BOOKSHELF, "biblioteca"},
        {ITEM_ARMCHAIR, "sillon"},
};
}  // namespace

std::string item_name(uint16_t type) {
    for (const ItemName& entry: ITEM_NAMES) {
        if (entry.type == type)
            return entry.name;
    }
    return "item_" + std::to_string(type);
}

std::optional<uint16_t> item_from_name(const std::string& name) {
    for (const ItemName& entry: ITEM_NAMES) {
        if (name == entry.name)
            return entry.type;
    }
    return std::nullopt;
}
