#include "player.h"

#include "../../common_src/protocol_constants.h"
#include "../../sdl_src/sdl_constants.h"
using namespace Protocol_constants;
using namespace SDL_Constants;

#define ENTITY_TYPE_PLAYER 0
#define ENTITY_STATE_IDLE 0
constexpr int EXHAUSTED_PERCENT = 10;
constexpr int BADLY_HURT_PERCENT = 20;


Player::Player(uint16_t id, const std::string& name, uint8_t initial_zone, uint16_t x, uint16_t y,
               uint16_t hp, uint16_t energy, uint16_t gold, std::vector<SkinLayerDTO> skin):
        id(id),
        name(name),
        current_zone(initial_zone),
        pos_x(x),
        pos_y(y),
        direction(DOWN),
        hp(hp),
        energy(energy),
        gold(gold),
        skin(skin),
        max_hp(hp),
        max_energy(energy) {}

void Player::move(uint8_t new_direction, uint16_t step) {
    this->direction = new_direction;

    switch (new_direction) {
        case UP:
            if (pos_y >= step)
                pos_y -= step;
            break;
        case DOWN:
            if (step <= MAX_POS_Y && pos_y <= MAX_POS_Y - step)
                pos_y += step;
            break;
        case RIGHT:
            if (step <= MAX_POS_X && pos_x <= MAX_POS_X - step)
                pos_x += step;
            break;
        case LEFT:
            if (pos_x >= step)
                pos_x -= step;
            break;
        default:
            break;
    }
}

void Player::change_zone(uint8_t new_zone, uint16_t spawn_x, uint16_t spawn_y) {
    this->current_zone = new_zone;
    this->pos_x = spawn_x;
    this->pos_y = spawn_y;
}

void Player::decrease_hp(uint16_t damage) { hp = damage >= hp ? 0 : hp - damage; }

ServerResponseDTO Player::build_movement_dto() const {
    ServerResponseDTO dto{};
    dto.domain = MOVEMENT;
    dto.action = this->direction;
    dto.actor_id = this->id;
    dto.pos_x = this->pos_x;
    dto.pos_y = this->pos_y;
    dto.energy = this->energy;
    return dto;
}

EntityDTO Player::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = this->id;
    ent.type = ENTITY_TYPE_PLAYER;
    ent.pos_x = this->pos_x;
    ent.pos_y = this->pos_y;
    ent.direction = this->direction;
    ent.state = ENTITY_STATE_IDLE;
    ent.hp = this->hp;
    ent.energy = this->energy;
    return ent;
}

void Player::spend_energy(uint16_t amount) {
    if (this->energy >= amount) {
        this->energy -= amount;
    } else {
        this->energy = 0;
    }
}

void Player::take_damage(uint16_t amount) {
    if (this->hp >= amount) {
        this->hp -= amount;
    } else {
        this->hp = 0;
    }
}

bool Player::is_exhausted() const {
    return this->energy * 100 <= this->max_energy * EXHAUSTED_PERCENT;
}

bool Player::is_badly_hurt() const { return this->hp * 100 <= this->max_hp * BADLY_HURT_PERCENT; }

bool Player::is_unconscious() const { return this->hp == 0 or this->energy == 0; }

void Player::restore_full() {
    this->hp = this->max_hp;
    this->energy = this->max_energy;
}

void Player::restore_half() {
    this->hp = this->max_hp / 2;
    this->energy = this->max_energy / 2;
}
