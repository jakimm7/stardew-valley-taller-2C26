#include "crop.h"

#include "../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Crop::Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature):
        seed(seed),
        harvest(harvest),
        days_grown(0),
        days_to_mature(days_to_mature),
        watered(false) {}

std::optional<Crop> Crop::from_seed(uint16_t seed_type, const CropsConfig& config) {
    switch (seed_type) {
        case ITEM_STRAWBERRY_SEED:
            return Crop(seed_type, ITEM_STRAWBERRY, config.strawberry_days);
        case ITEM_SPRING_ONION_SEED:
            return Crop(seed_type, ITEM_SPRING_ONION, config.spring_onion_days);
        case ITEM_POTATO_SEED:
            return Crop(seed_type, ITEM_POTATO, config.potato_days);
        case ITEM_PUMPKIN_SEED:
            return Crop(seed_type, ITEM_PUMPKIN, config.pumpkin_days);
        default:
            return std::nullopt;
    }
}

uint16_t Crop::seed_type() const { return seed; }

uint16_t Crop::harvest_item() const { return harvest; }

bool Crop::is_mature() const { return days_grown >= days_to_mature; }
