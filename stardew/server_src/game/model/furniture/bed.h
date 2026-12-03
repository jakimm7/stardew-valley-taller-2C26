#ifndef BED_H
#define BED_H

#include <cstdint>

#include "../../../../common_src/dtos.h"

class Bed {
private:
    uint16_t owner_id;
    uint16_t pos_x;
    uint16_t pos_y;
    uint16_t width;
    uint16_t height;

public:
    Bed(uint16_t owner_id, uint16_t x, uint16_t y, uint16_t width, uint16_t height);

    uint16_t get_owner_id() const;
    uint16_t get_x() const;
    uint16_t get_y() const;

    bool contains(uint16_t px, uint16_t py) const;
    EntityDTO to_entity_dto() const;
};

#endif
