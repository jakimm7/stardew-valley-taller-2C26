#ifndef HOUSE_CONFIG_H
#define HOUSE_CONFIG_H

#include <cstdint>
#include <vector>

struct BedPosition {
    uint16_t x;
    uint16_t y;
};

struct HouseConfig {
    uint16_t bed_width;
    uint16_t bed_height;
    std::vector<BedPosition> beds;
};

#endif
