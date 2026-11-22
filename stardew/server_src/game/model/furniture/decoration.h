#ifndef DECORATION_H
#define DECORATION_H

#include <cstdint>

#include "../../../../common_src/dtos.h"

// Mueble de decoracion colocado en una zona (casa o granja). Posicion y tamaño en px.
class Decoration {
private:
    uint16_t id;
    uint8_t zone;
    uint16_t item_type;
    uint16_t pos_x;
    uint16_t pos_y;
    uint16_t width;
    uint16_t height;

public:
    Decoration(uint16_t id, uint8_t zone, uint16_t item_type, uint16_t x, uint16_t y,
               uint16_t width, uint16_t height);

    uint16_t get_id() const { return id; }
    uint8_t get_zone() const { return zone; }
    uint16_t get_item_type() const { return item_type; }
    uint16_t get_x() const { return pos_x; }
    uint16_t get_y() const { return pos_y; }

    void move_to(uint16_t x, uint16_t y);
    bool overlaps(int x, int y, int w, int h) const;
    EntityDTO to_entity_dto() const;
};

#endif
