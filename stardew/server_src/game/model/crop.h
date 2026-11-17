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
    uint16_t dry_days_to_wither;
    uint16_t days_dry;  // dias seguidos que empezaron sin que lo hayan regado
    bool watered;
    bool withered;  // se reseco: no crece ni se riega, solo se puede sacar

    Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature, const CropsConfig& config);

public:
    static std::optional<Crop> from_seed(uint16_t seed_type, const CropsConfig& config);
    // Reconstruye un cultivo guardado, con los dias que ya crecio y si estaba regado.
    static std::optional<Crop> from_save(uint16_t seed_type, uint16_t days_grown, bool watered,
                                         uint16_t days_dry, bool withered,
                                         const CropsConfig& config);

    uint16_t seed_type() const;
    uint16_t harvest_item() const;
    bool is_mature() const;
    uint8_t growth_state() const;

    // Riego: dura hasta el proximo dia. Devuelve false si ya estaba regado, maduro o reseco.
    bool water();
    bool is_watered() const;
    bool is_withered() const;
    uint16_t get_days_grown() const;
    uint16_t get_days_dry() const;

    // Al empezar un dia: si estaba regado crece un dia; si no, suma un dia seco y despues de
    // `dry_days_to_wither` seguidos se reseca. Devuelve true si se reseco justo hoy.
    bool grow_one_day();
};

#endif
