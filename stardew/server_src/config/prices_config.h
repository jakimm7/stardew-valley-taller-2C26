#ifndef PRICES_CONFIG_H
#define PRICES_CONFIG_H

#include <array>
#include <cstdint>

struct PricesConfig {
    uint16_t coal;
    uint16_t lapislazuli;
    uint16_t silver;
    uint16_t gold;

    uint16_t strawberry;
    uint16_t spring_onion;
    uint16_t potato;
    uint16_t pumpkin;

    uint16_t milk;
    uint16_t egg;

    uint16_t cow;
    uint16_t chicken;

    // Multiplicador del precio de venta por calidad, indexado por QUALITY_BASE..QUALITY_PERFECT
    std::array<float, 5> quality_multipliers;
};

#endif
