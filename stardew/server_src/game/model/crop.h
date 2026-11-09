#ifndef __CROP_H__
#define __CROP_H__

#include <cstdint>
#include <optional>

#include "../../config/crops_config.h"

class Crop {
private:
    uint16_t seed;
    uint16_t harvest;
    uint16_t days_grown;
    uint16_t days_to_mature;
    bool watered;

    Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature);

public:
    static std::optional<Crop> from_seed(uint16_t seed_type, const CropsConfig& config);

    uint16_t seed_type() const;
    uint16_t harvest_item() const;
    bool is_mature() const;
};

#endif
