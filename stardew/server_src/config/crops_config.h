#ifndef CROPS_CONFIG_H
#define CROPS_CONFIG_H

#include <cstdint>

// Riegos que necesita un cultivo por dia. El dia se divide en `per_day` ventanas iguales y en
// cada una el cultivo pide agua de nuevo.
struct CropWatering {
    uint8_t per_day;
    uint8_t skippable;  // riegos que puede perderse en un dia y crecer igual
};

// Cuantos dias tarda cada cultivo en madurar desde que se planta ([crops] en server.toml).
struct CropsConfig {
    uint16_t strawberry_days;
    uint16_t spring_onion_days;
    uint16_t potato_days;
    uint16_t pumpkin_days;
    CropWatering strawberry_watering;
    CropWatering spring_onion_watering;
    CropWatering potato_watering;
    CropWatering pumpkin_watering;
    // Fraccion del crecimiento (0 a 1) que el cultivo se ve como brote antes de pasar a intermedio
    double sprout_ratio;
    // Dias seguidos sin regar despues de los cuales el cultivo (no maduro) se reseca y muere
    uint16_t dry_days_to_wither;
};

// Como se calcula la calidad al cosechar ([crop_quality] en server.toml).
struct CropQualityConfig {
    double water_weight;          // peso del riego en el puntaje (el resto es la cosecha)
    uint16_t harvest_grace_days;  // esperar esto o mas para cosechar da puntaje de cosecha 0
    double luck_min;              // la suerte multiplica el puntaje, al azar en [min, max]
    double luck_max;
    double good;                  // puntaje minimo (0 a 1) para cada calidad
    double excellent;
    double incredible;
    double perfect;
};

#endif
