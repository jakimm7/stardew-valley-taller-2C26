#include "cow.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Cow::Cow(uint16_t id, uint16_t x, uint16_t y): Animal(id, ANIMAL_COW, x, y) {}

uint16_t Cow::product_item() const { return ITEM_MILK; }

uint16_t Cow::days_per_product(const AnimalsConfig& cfg) const {
    return cfg.cow_days_per_product;
}

bool Cow::needs_care() const { return true; }
