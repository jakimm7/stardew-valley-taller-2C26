#ifndef ITEM_H
#define ITEM_H

#include <cstdint>
#include <optional>

#include "../../config/prices_config.h"

enum class ItemCategory { NONE, TOOL, SEED, FOOD };

struct Item {
    uint16_t type;
    uint8_t quality;
    uint8_t quantity;
};

ItemCategory item_category(uint16_t type);
bool is_starter_item(uint16_t type);
float quality_multiplier(uint8_t quality);
std::optional<uint16_t> unit_sell_price(const Item& item, const PricesConfig& prices);

#endif
