#ifndef GIFTS_CONFIG_H
#define GIFTS_CONFIG_H

#include <cstdint>

// Regalos entre jugadores ([gifts] en server.toml).
struct GiftsConfig {
    uint16_t range;          // distancia maxima (px) entre los dos jugadores para ofrecer
    uint16_t offer_seconds;  // segundos reales que tiene el otro para aceptar o rechazar
};

#endif
