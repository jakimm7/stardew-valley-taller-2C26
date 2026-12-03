#include "decoration.h"

#include "../../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Decoration::Decoration(uint16_t id, uint8_t zone, uint16_t item_type, uint16_t x, uint16_t y,
                       uint16_t width, uint16_t height):
        id(id),
        zone(zone),
        item_type(item_type),
        pos_x(x),
        pos_y(y),
        width(width),
        height(height) {}

void Decoration::move_to(uint16_t x, uint16_t y) {
    pos_x = x;
    pos_y = y;
}

bool Decoration::overlaps(int x, int y, int w, int h) const {
    return x < pos_x + width && pos_x < x + w && y < pos_y + height && pos_y < y + h;
}

EntityDTO Decoration::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = id;
    ent.type = ENTITY_TYPE_FURNITURE;
    ent.pos_x = pos_x;
    ent.pos_y = pos_y;
    ent.width = width;
    ent.height = height;
    ent.kind = static_cast<uint8_t>(item_type);
    return ent;
}
