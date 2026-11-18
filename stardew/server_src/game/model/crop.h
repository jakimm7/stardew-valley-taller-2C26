#ifndef __CROP_H__
#define __CROP_H__

#include <cstdint>
#include <optional>
#include <random>

#include "../../config/crops_config.h"
#include "../game_saver.h"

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
    // Para la calidad al cosechar:
    uint16_t watered_at;            // minuto del dia en que lo regaron hoy
    uint32_t water_delay_total;     // suma de los retrasos del riego (min) de los dias que pidio agua
    uint16_t days_needing_water;    // cuantos dias pidio agua (para sacar el promedio)
    uint16_t days_waiting_harvest;  // dias que empezaron con el cultivo ya maduro

    Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature, const CropsConfig& config);

public:
    static std::optional<Crop> from_seed(uint16_t seed_type, const CropsConfig& config);
    // Reconstruye el cultivo guardado en esa baldosa.
    static std::optional<Crop> from_save(const TileSave& tile, const CropsConfig& config);

    uint16_t seed_type() const;
    uint16_t harvest_item() const;
    bool is_mature() const;
    uint8_t growth_state() const;

    // Riego: dura hasta el proximo dia. `minute` son los minutos de juego pasados hoy (cuanto
    // tardaron en regarlo). Devuelve false si ya estaba regado, maduro o reseco.
    bool water(uint16_t minute);
    bool is_watered() const;
    bool is_withered() const;
    uint16_t get_days_grown() const;
    uint16_t get_days_dry() const;
    uint16_t get_watered_at() const;
    uint32_t get_water_delay_total() const;
    uint16_t get_days_needing_water() const;
    uint16_t get_days_waiting_harvest() const;

    // Calidad (QUALITY_BASE..QUALITY_PERFECT) si se cosecha ahora, a `minute` minutos del dia:
    // depende de que tan rapido lo regaron, que tan rapido se cosecha y de la suerte.
    uint8_t harvest_quality(uint16_t minute, const CropQualityConfig& cfg,
                            std::mt19937& rng) const;

    // Al empezar un dia: si estaba regado crece un dia; si no, suma un dia seco y despues de
    // `dry_days_to_wither` seguidos se reseca. Devuelve true si se reseco justo hoy.
    bool grow_one_day();
};

#endif
