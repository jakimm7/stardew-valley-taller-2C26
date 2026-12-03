#ifndef ITEM_H
#define ITEM_H

#include <cstdint>
#include <optional>
#include <string>

#include "../../config/prices_config.h"

enum class ItemCategory { NONE, TOOL, SEED };

struct Item {
    uint16_t type;
    uint8_t quality;
    uint8_t quantity;
};

ItemCategory item_category(uint16_t type);
bool is_starter_item(uint16_t type);
// Multiplicador del precio segun la calidad (de [prices] quality_multipliers).
float quality_multiplier(uint8_t quality, const PricesConfig& prices);
std::optional<uint16_t> unit_sell_price(const Item& item, const PricesConfig& prices);

// Nombre de un item en los comandos de los comerciantes y en el config (ej. "semilla_papa").
std::string item_name(uint16_t type);
// "buena", "excelente", "increible", "perfecta"; vacio para la calidad base.
std::string quality_name(uint8_t quality);
std::optional<uint16_t> item_from_name(const std::string& name);

#endif
