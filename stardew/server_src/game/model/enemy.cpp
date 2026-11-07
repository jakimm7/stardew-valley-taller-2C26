#include "enemy.h"
#include "../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

Enemy::Enemy(uint16_t id, uint8_t kind, uint8_t zone, uint16_t x, uint16_t y, uint16_t hp):
        id(id),
        kind(kind),
        zone(zone),
        pos_x(x),
        pos_y(y),
        direction(DOWN),
        hp(hp),
        moved(false) {}

uint8_t Enemy::get_zone() const { return this->zone; }
bool Enemy::has_moved() const { return this->moved; }
void Enemy::clear_moved() { this->moved = false; }

EntityDTO Enemy::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = this->id;
    ent.type = ENTITY_TYPE_MONSTER;
    ent.kind = this->kind;
    ent.pos_x = this->pos_x;
    ent.pos_y = this->pos_y;
    ent.direction = this->direction;
    ent.hp = this->hp;
    ent.state = ENTITY_STATE_IDLE;
    return ent;
}

