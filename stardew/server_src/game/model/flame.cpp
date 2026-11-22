#include "flame.h"

#include <algorithm>
#include <cmath>

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

Flame::Flame(uint16_t id, uint8_t kind, uint8_t zone, float x, float y, float target_x,
             float target_y, float speed, uint16_t damage, float max_distance):
        id(id),
        kind(kind),
        zone(zone),
        x(x),
        y(y),
        dir_x(0.0f),
        dir_y(1.0f),
        speed(speed),
        damage(damage),
        distance_left(max_distance) {
    const float dx = target_x - x;
    const float dy = target_y - y;
    const float distance = std::hypot(dx, dy);
    if (distance > 0.0f) {
        dir_x = dx / distance;
        dir_y = dy / distance;
    }
}

void Flame::advance(int ticks) {
    const float step = speed * ticks;
    x += dir_x * step;
    y += dir_y * step;
    distance_left -= step;
}

bool Flame::is_spent() const { return distance_left <= 0.0f; }

bool Flame::hits(uint16_t px, uint16_t py, uint16_t range) const {
    return std::abs(px - x) <= range && std::abs(py - y) <= range;
}

uint8_t Flame::get_zone() const { return zone; }

uint16_t Flame::get_x() const { return static_cast<uint16_t>(std::clamp<float>(x, 0, MAX_POS_X)); }

uint16_t Flame::get_y() const { return static_cast<uint16_t>(std::clamp<float>(y, 0, MAX_POS_Y)); }

uint16_t Flame::get_damage() const { return damage; }

EntityDTO Flame::to_entity_dto() const {
    EntityDTO entity{};
    entity.entity_id = id;
    entity.type = ENTITY_TYPE_FLAME;
    entity.kind = kind;
    entity.pos_x = get_x();
    entity.pos_y = get_y();
    return entity;
}
