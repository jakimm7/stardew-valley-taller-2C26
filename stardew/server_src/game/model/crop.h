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
    uint16_t sprout_days;  // dias que se ve como brote antes de pasar a intermedio
    bool watered;

    Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature, double sprout_ratio);

public:
    static std::optional<Crop> from_seed(uint16_t seed_type, const CropsConfig& config);
    // Reconstruye un cultivo guardado, con los dias que ya crecio y si estaba regado.
    static std::optional<Crop> from_save(uint16_t seed_type, uint16_t days_grown, bool watered,
                                         const CropsConfig& config);

    uint16_t seed_type() const;
    uint16_t harvest_item() const;
    bool is_mature() const;
    uint8_t growth_state() const;

    // Riego: dura hasta el proximo dia. Devuelve false si ya estaba regado o ya esta maduro.
    bool water();
    bool is_watered() const;
    uint16_t get_days_grown() const;

    // Al empezar un dia: si estaba regado crece un dia; despues se seca.
    void grow_one_day();
};

#endif
