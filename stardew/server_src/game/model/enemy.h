#ifndef __ENEMY_H__
#define __ENEMY_H__

#include "../../../common_src/dtos.h"
#include <cstdint>

class Enemy {
private:
    uint16_t id;
    uint8_t kind;  // MONSTER_*: que monstruo es
    uint8_t zone;
    uint16_t pos_x;
    uint16_t pos_y;
    uint8_t direction;
    uint16_t hp;
    bool moved;  // true si cambio desde el ultimo ENTITY_UPDATE

public:
    Enemy(uint16_t id, uint8_t kind, uint8_t zone, uint16_t x, uint16_t y, uint16_t hp);
    virtual ~Enemy() = default;

    EntityDTO to_entity_dto() const;
    uint8_t get_zone() const;
    bool has_moved() const;
    void clear_moved();
};

#endif
