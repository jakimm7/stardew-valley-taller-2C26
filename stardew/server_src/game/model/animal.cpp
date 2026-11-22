#include "animal.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

Animal::Animal(uint16_t id, uint8_t kind, uint16_t x, uint16_t y):
        id(id),
        kind(kind),
        x(x),
        y(y),
        home_x(x),
        home_y(y),
        target_x(x),
        target_y(y),
        wait_ticks(0),
        direction(DOWN),
        days_since_product(0),
        product_ready(false),
        moved(false) {}

uint16_t Animal::get_x() const { return static_cast<uint16_t>(std::lround(x)); }

uint16_t Animal::get_y() const { return static_cast<uint16_t>(std::lround(y)); }

bool Animal::advance_day(const AnimalsConfig& cfg) {
    if (product_ready)
        return false;  // la vaca sin ordenar no acumula: sigue lista
    days_since_product++;
    if (days_since_product < days_per_product(cfg))
        return false;
    product_ready = true;
    moved = true;  // cambia el estado que ve el cliente
    return true;
}

void Animal::make_ready() {
    product_ready = true;
    days_since_product = 0;
    moved = true;
}

void Animal::collect() {
    product_ready = false;
    days_since_product = 0;
    moved = true;
}

void Animal::restore(uint16_t days_since, bool ready) {
    days_since_product = days_since;
    product_ready = ready;
}

bool Animal::move_towards(float tx, float ty, float step) {
    const float dx = tx - x;
    const float dy = ty - y;
    const float distance = std::hypot(dx, dy);
    const long old_x = std::lround(x);
    const long old_y = std::lround(y);
    bool arrived = distance <= step;
    if (arrived) {
        x = tx;
        y = ty;
    } else {
        x += dx / distance * step;
        y += dy / distance * step;
        direction = std::abs(dx) > std::abs(dy) ? (dx > 0 ? RIGHT : LEFT) : (dy > 0 ? DOWN : UP);
    }
    if (std::lround(x) != old_x || std::lround(y) != old_y)
        moved = true;
    return arrived;
}

void Animal::wander(int ticks, std::mt19937& rng, const AnimalsConfig& cfg,
                    const std::function<bool(int, int)>& can_stand) {
    if (wait_ticks > 0) {
        wait_ticks -= ticks;
        return;
    }
    const float from_x = x;
    const float from_y = y;
    const bool arrived = move_towards(target_x, target_y, cfg.wander_speed * ticks);
    if (!can_stand((get_x() + TILE_SIZE / 2) / TILE_SIZE, (get_y() + TILE_SIZE / 2) / TILE_SIZE)) {
        x = from_x;
        y = from_y;
        target_x = x;
        target_y = y;
        return;
    }
    if (arrived) {
        std::uniform_int_distribution<int> wait(cfg.wander_min_wait_ticks,
                                                cfg.wander_max_wait_ticks);
        std::uniform_real_distribution<float> offset(-cfg.wander_radius, cfg.wander_radius);
        wait_ticks = wait(rng);
        target_x = std::clamp(home_x + offset(rng), 0.0f, float(MAX_POS_X));
        target_y = std::clamp(home_y + offset(rng), 0.0f, float(MAX_POS_Y));
    }
}

bool Animal::is_near(int px, int py, int range) const {
    const int center_x = get_x() + TILE_SIZE / 2;
    const int center_y = get_y() + TILE_SIZE / 2;
    return std::abs(px - center_x) <= range && std::abs(py - center_y) <= range;
}

EntityDTO Animal::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = id;
    ent.type = ENTITY_TYPE_ANIMAL;
    ent.kind = kind;
    ent.pos_x = get_x();
    ent.pos_y = get_y();
    ent.direction = direction;
    ent.state = product_ready && needs_care() ? ANIMAL_STATE_READY : ANIMAL_STATE_IDLE;
    return ent;
}
