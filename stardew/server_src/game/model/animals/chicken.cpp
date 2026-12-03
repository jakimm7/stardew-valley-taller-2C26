#include "chicken.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Chicken::Chicken(uint16_t id, uint16_t x, uint16_t y): Animal(id, ANIMAL_CHICKEN, x, y) {}

uint16_t Chicken::product_item() const { return ITEM_EGG; }

uint16_t Chicken::days_per_product(const AnimalsConfig& cfg) const {
    return cfg.chicken_days_per_product;
}

bool Chicken::needs_care() const { return false; }
