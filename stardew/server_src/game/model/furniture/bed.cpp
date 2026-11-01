#include "bed.h"

Bed::Bed(uint16_t owner_id, uint16_t x, uint16_t y, uint16_t width, uint16_t height):
        owner_id(owner_id), pos_x(x), pos_y(y), width(width), height(height) {}

bool Bed::contains(uint16_t px, uint16_t py) const {
    return px >= this->pos_x && px < this->pos_x + this->width && py >= this->pos_y &&
           py < this->pos_y + this->height;
}

uint16_t Bed::get_owner_id() const { return owner_id; }
uint16_t Bed::get_x() const { return pos_x; }
uint16_t Bed::get_y() const { return pos_y; }
