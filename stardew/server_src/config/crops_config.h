#ifndef CROPS_CONFIG_H
#define CROPS_CONFIG_H

#include <cstdint>

// Cuantos dias tarda cada cultivo en madurar desde que se planta ([crops] en server.toml).
struct CropsConfig {
    uint16_t strawberry_days;
    uint16_t spring_onion_days;
    uint16_t potato_days;
    uint16_t pumpkin_days;
    // Fraccion del crecimiento (0 a 1) que el cultivo se ve como brote antes de pasar a intermedio
    double sprout_ratio;
    // Dias seguidos sin regar despues de los cuales el cultivo (no maduro) se reseca y muere
    uint16_t dry_days_to_wither;
};

#endif
