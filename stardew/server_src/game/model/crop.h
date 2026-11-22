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
    uint16_t days_dry;  // dias seguidos que terminaron sin los riegos necesarios
    bool withered;      // se reseco: no crece ni se riega, solo se puede sacar
    // Riego: el dia se divide en `waterings_per_day` ventanas iguales y en cada una pide agua.
    uint8_t waterings_per_day;
    uint8_t skippable_waterings;  // riegos que puede perderse en un dia y crecer igual (papa)
    uint8_t waterings_today;      // en cuantas ventanas de hoy lo regaron
    int8_t last_watered_window;   // ultima ventana de hoy en la que lo regaron (-1: ninguna)
    // Para la calidad al cosechar:
    uint32_t water_delay_total;     // suma de los retrasos del riego (min) de los dias que pidio agua
    uint16_t days_needing_water;    // cuantos dias pidio agua (para sacar el promedio)
    uint16_t days_waiting_harvest;  // dias que empezaron con el cultivo ya maduro

    Crop(uint16_t seed, uint16_t harvest, uint16_t days_to_mature, const CropWatering& watering,
         const CropsConfig& config);

    // Largo (en minutos de juego) de cada ventana de riego de este cultivo.
    uint16_t window_minutes() const;

public:
    static std::optional<Crop> from_seed(uint16_t seed_type, const CropsConfig& config);
    // Reconstruye el cultivo guardado en esa baldosa.
    static std::optional<Crop> from_save(const TileSave& tile, const CropsConfig& config);

    uint16_t seed_type() const;
    uint16_t harvest_item() const;
    bool is_mature() const;
    uint8_t growth_state() const;

    // Ventana de riego (0..waterings_per_day-1) a la que pertenece `minute` (minutos de hoy).
    uint8_t window_at(uint16_t minute) const;
    // true si a `minute` el cultivo pide agua: sigue creciendo y no lo regaron en esta ventana.
    bool needs_water(uint16_t minute) const;
    // Riega en la ventana de `minute`; el retraso desde que empezo la ventana baja la calidad.
    // Devuelve false si no necesita agua ahora (ya regado en esta ventana, maduro o reseco).
    bool water(uint16_t minute);
    // Cheat: cuenta como todos los riegos de hoy, sin retraso. False si no necesita agua hoy.
    bool water_whole_day();
    bool is_withered() const;
    uint8_t get_waterings_per_day() const;
    uint8_t get_waterings_today() const;
    int8_t get_last_watered_window() const;
    uint16_t get_days_grown() const;
    uint16_t get_days_dry() const;
    uint32_t get_water_delay_total() const;
    uint16_t get_days_needing_water() const;
    uint16_t get_days_waiting_harvest() const;

    // Calidad (QUALITY_BASE..QUALITY_PERFECT) si se cosecha ahora, a `minute` minutos del dia:
    // depende de que tan rapido lo regaron, que tan rapido se cosecha y de la suerte.
    uint8_t harvest_quality(uint16_t minute, const CropQualityConfig& cfg,
                            std::mt19937& rng) const;

    // Al empezar un dia: si recibio los riegos de ayer (salvo los que puede saltear) crece un
    // dia; si no, no crece y suma un dia seco, y despues de `dry_days_to_wither` seguidos se
    // reseca. Devuelve true si se reseco justo hoy.
    bool grow_one_day();
};

#endif
