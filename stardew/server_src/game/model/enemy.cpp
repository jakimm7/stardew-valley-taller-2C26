#include "enemy.h"

#include <algorithm>
#include <cmath>

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

Enemy::Enemy(uint16_t id, uint8_t kind, uint8_t zone, uint16_t x, uint16_t y,
             const EnemyStats& stats):
        id(id),
        group_id(id),
        kind(kind),
        zone(zone),
        x(x),
        y(y),
        spawn_x(x),
        spawn_y(y),
        target_x(x),
        target_y(y),
        wait_ticks(0),
        direction(DOWN),
        hp(stats.hp),
        max_hp(stats.hp),
        damage(stats.damage),
        moved(false),
        attack_cooldown(0),
        revive_ticks_left(0),
        reviving(false),
        stun_ticks(0) {}

uint8_t Enemy::get_zone() const { return this->zone; }
uint16_t Enemy::get_x() const { return static_cast<uint16_t>(std::lround(this->x)); }
uint16_t Enemy::get_y() const { return static_cast<uint16_t>(std::lround(this->y)); }
bool Enemy::has_moved() const { return this->moved; }
void Enemy::clear_moved() { this->moved = false; }

bool Enemy::is_near(uint16_t px, uint16_t py, uint16_t range) const {
    return std::abs(px - this->x) <= range && std::abs(py - this->y) <= range;
}

void Enemy::take_damage(uint16_t damage) {
    if (is_dead())
        return;
    this->hp = damage >= this->hp ? 0 : this->hp - damage;
    this->moved = true;
    if (is_dead())
        on_death();
}

void Enemy::on_death() {}

bool Enemy::can_be_knocked_back() const { return true; }

void Enemy::knock_back(float from_x, float from_y, float distance, int stun,
                       const std::function<bool(int, int)>& can_stand) {
    float dx = x + TILE_SIZE / 2.0f - from_x;
    float dy = y + TILE_SIZE / 2.0f - from_y;
    const float length = std::hypot(dx, dy);
    if (length < 0.01f) {  // justo encima del jugador: lo empuja hacia abajo
        dx = 0.0f;
        dy = 1.0f;
    } else {
        dx /= length;
        dy /= length;
    }
    for (int step = 0; step < static_cast<int>(distance); step++) {
        const float from_step_x = x;
        const float from_step_y = y;
        set_position(x + dx, y + dy);
        if (!stands_on_free_tile(can_stand)) {
            set_position(from_step_x, from_step_y);
            break;
        }
    }
    stun_ticks = stun;
}

bool Enemy::tick_stun(int ticks) {
    if (stun_ticks <= 0)
        return false;
    stun_ticks -= ticks;
    return true;
}

uint16_t Enemy::get_id() const { return this->id; }

uint16_t Enemy::get_group_id() const { return this->group_id; }

uint8_t Enemy::get_kind() const { return this->kind; }

void Enemy::join_group(uint16_t group) { this->group_id = group; }

bool Enemy::is_dead() const { return this->hp == 0; }

bool Enemy::is_killable() const { return true; }

uint16_t Enemy::melee_damage() const { return this->damage; }

float Enemy::speed_factor() const { return 1.0f; }

void Enemy::cool_down(int ticks) {
    this->attack_cooldown = std::max(0, this->attack_cooldown - ticks);
}

bool Enemy::can_attack() const { return this->attack_cooldown == 0; }

void Enemy::start_attack_cooldown(int ticks) { this->attack_cooldown = ticks; }

std::optional<Item> Enemy::roll_drop(std::mt19937&) const { return std::nullopt; }

bool Enemy::can_revive() const { return false; }

void Enemy::start_revival(int ticks) {
    this->reviving = true;
    this->revive_ticks_left = ticks;
}

bool Enemy::is_reviving() const { return this->reviving; }

bool Enemy::advance_revival(int ticks) {
    if (!this->reviving)
        return false;
    this->revive_ticks_left -= ticks;
    if (this->revive_ticks_left > 0)
        return false;
    this->reviving = false;
    this->hp = this->max_hp;
    this->moved = true;
    return true;
}

// Avanza hacia (tx, ty) a lo sumo `step` pixeles. Devuelve true si llego.
bool Enemy::move_towards(float tx, float ty, float step) {
    const float dx = tx - x;
    const float dy = ty - y;
    const float distance = std::hypot(dx, dy);
    if (distance <= step) {  // llega en este tick
        set_position(tx, ty);
        return true;
    }
    set_position(x + dx / distance * step, y + dy / distance * step);
    direction = std::abs(dx) > std::abs(dy) ? (dx > 0 ? RIGHT : LEFT) : (dy > 0 ? DOWN : UP);
    return false;
}

void Enemy::set_position(float new_x, float new_y) {
    if (std::lround(new_x) != std::lround(x) || std::lround(new_y) != std::lround(y))
        moved = true;
    x = new_x;
    y = new_y;
}

bool Enemy::stands_on_free_tile(const std::function<bool(int, int)>& can_stand) const {
    return can_stand((get_x() + TILE_SIZE / 2) / TILE_SIZE, (get_y() + TILE_SIZE / 2) / TILE_SIZE);
}

void Enemy::wander(int ticks, std::mt19937& rng, const EnemyMovementConfig& cfg,
                   const std::function<bool(int, int)>& can_stand) {
    if (wait_ticks > 0) {
        wait_ticks -= ticks;
        return;
    }
    const float from_x = x;
    const float from_y = y;
    const bool arrived =
            move_towards(target_x, target_y, cfg.wander_speed * speed_factor() * ticks);
    if (!stands_on_free_tile(can_stand)) {
        set_position(from_x, from_y);
        target_x = x;
        target_y = y;
        return;
    }
    if (arrived) {
        std::uniform_int_distribution<int> wait(cfg.wander_min_wait_ticks,
                                                cfg.wander_max_wait_ticks);
        std::uniform_real_distribution<float> offset(-cfg.wander_radius, cfg.wander_radius);
        wait_ticks = wait(rng);
        target_x = std::clamp(spawn_x + offset(rng), 0.0f, float(MAX_POS_X));
        target_y = std::clamp(spawn_y + offset(rng), 0.0f, float(MAX_POS_Y));
    }
}

void Enemy::chase(uint16_t px, uint16_t py, int ticks, float stop_distance,
                  const EnemyMovementConfig& cfg, const std::function<bool(int, int)>& can_stand) {
    wait_ticks = 0;
    target_x = spawn_x;
    target_y = spawn_y;

    const float dx = px - x;
    const float dy = py - y;
    const float distance = std::hypot(dx, dy);
    if (distance <= stop_distance) {
        direction = std::abs(dx) > std::abs(dy) ? (dx > 0 ? RIGHT : LEFT) : (dy > 0 ? DOWN : UP);
        return;
    }
    const float from_x = x;
    const float from_y = y;
    move_towards(px, py,
                 std::min(cfg.chase_speed * speed_factor() * ticks, distance - stop_distance));
    if (!stands_on_free_tile(can_stand))
        set_position(from_x, from_y);
}

EntityDTO Enemy::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = this->id;
    ent.type = ENTITY_TYPE_MONSTER;
    ent.kind = this->kind;
    ent.pos_x = get_x();
    ent.pos_y = get_y();
    ent.direction = this->direction;
    ent.hp = this->hp;
    ent.state = is_dead() ? ENTITY_STATE_REVIVING : ENTITY_STATE_IDLE;
    return ent;
}

std::optional<Flame> Enemy::try_shoot(uint16_t /*target_x*/, uint16_t /*target_y*/,
                                      uint16_t& /*next_flame_id*/, std::mt19937& /*rng*/) {
    return std::nullopt;
}
