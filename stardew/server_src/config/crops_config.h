#ifndef CROPS_CONFIG_H
#define CROPS_CONFIG_H

#include <cstdint>

// Cuantos dias tarda cada cultivo en madurar desde que se planta ([crops] en server.toml).
struct CropsConfig {
    uint16_t strawberry_days;
    uint16_t spring_onion_days;
    uint16_t potato_days;
    uint16_t pumpkin_days;
};

#endif
