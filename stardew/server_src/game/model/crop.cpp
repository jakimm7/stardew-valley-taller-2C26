#include "crop.h"

#include <algorithm>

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

uint8_t Crop::growth_state() const {
    if (days_grown < days_to_mature / 2){
        return CROP_STATE_SPROUT;
    } else if (days_grown < days_to_mature){
        return CROP_STATE_GROWING;
    } else {
        return CROP_STATE_MATURE;
    }
}

std::optional<Crop> Crop::from_save(uint16_t seed_type, uint16_t days_grown, bool watered,
                                    const CropsConfig& config) {
    std::optional<Crop> crop = from_seed(seed_type, config);
    if (crop) {
        crop->days_grown = std::min(days_grown, crop->days_to_mature);
        crop->watered = watered;
    }
    return crop;
}

bool Crop::water() {
    if (watered || is_mature())
        return false;
    watered = true;
    return true;
}

bool Crop::is_watered() const { return watered; }

uint16_t Crop::get_days_grown() const { return days_grown; }

void Crop::grow_one_day() {
    if (watered && !is_mature())
        days_grown++;
    watered = false;
}
