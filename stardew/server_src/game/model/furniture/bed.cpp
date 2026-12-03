#include "bed.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Bed::Bed(uint16_t owner_id, uint16_t x, uint16_t y, uint16_t width, uint16_t height):
        owner_id(owner_id), pos_x(x), pos_y(y), width(width), height(height) {}

bool Bed::contains(uint16_t px, uint16_t py) const {
    return px >= this->pos_x && px < this->pos_x + this->width && py >= this->pos_y &&
           py < this->pos_y + this->height;
}

uint16_t Bed::get_owner_id() const { return owner_id; }
uint16_t Bed::get_x() const { return pos_x; }
uint16_t Bed::get_y() const { return pos_y; }

EntityDTO Bed::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = this->owner_id;
    ent.type = ENTITY_TYPE_BED;
    ent.pos_x = this->pos_x;
    ent.pos_y = this->pos_y;
    ent.width = this->width;
    ent.height = this->height;
    return ent;
}
