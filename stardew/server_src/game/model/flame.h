#ifndef FLAME_H
#define FLAME_H

#include <cstdint>

#include "../../../common_src/dtos.h"

class Flame {
private:
    uint16_t id;
    uint8_t kind;
    uint8_t zone;
    float x, y;
    float dir_x, dir_y;
    float speed;
    uint16_t damage;
    float distance_left;

public:
    Flame(uint16_t id, uint8_t kind, uint8_t zone, float x, float y, float target_x, float target_y,
          float speed, uint16_t damage, float max_distance);

    void advance(int ticks);
    bool is_spent() const;
    bool hits(uint16_t px, uint16_t py, uint16_t range) const;

    uint8_t get_zone() const;
    uint16_t get_x() const;
    uint16_t get_y() const;
    uint16_t get_damage() const;
    EntityDTO to_entity_dto() const;
};

#endif
