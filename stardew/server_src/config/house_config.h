#ifndef HOUSE_CONFIG_H
#define HOUSE_CONFIG_H

#include <cstdint>
#include <map>
#include <vector>

struct BedPosition {
    uint16_t x;
    uint16_t y;
};

// Tamaño de un mueble de decoracion, en baldosas.
struct FurnitureSize {
    uint16_t width;
    uint16_t height;
};

struct HouseConfig {
    uint16_t bed_width;
    uint16_t bed_height;
    std::vector<BedPosition> beds;
    std::map<uint16_t, FurnitureSize> furniture;  // item del mueble -> tamaño
};

#endif
