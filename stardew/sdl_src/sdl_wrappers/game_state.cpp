#include "game_state.h"

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

std::string GameState::direction_to_state(uint8_t direction) {
    switch (direction) {
        case DOWN:
            return DOWN_MOVEMENT_STR;
        case RIGHT:
            return RIGHT_MOVEMENT_STR;
        case UP:
            return UP_MOVEMENT_STR;
        case LEFT:
            return LEFT_MOVEMENT_STR;
        default:
            return DOWN_MOVEMENT_STR;
    }
}

void GameState::update_entity(int id, int x, int y, uint8_t direction) {
    std::lock_guard<std::mutex> lock(m);
    entities[id].x = x;
    entities[id].y = y;
    entities[id].direction = direction_to_state(direction);
}

void GameState::update_entity_health(int id, uint8_t health) {
    std::lock_guard<std::mutex> lock(m);
    entities[id].hp = static_cast<int>(health);
}

void GameState::update_entity_energy(int id, uint8_t energy) {
    std::lock_guard<std::mutex> lock(m);
    entities[id].energy = static_cast<int>(energy);
}

void GameState::update_time(uint16_t day, uint8_t hour, uint8_t minute) {
    std::lock_guard<std::mutex> lock(m);
    time = {day, hour, minute};
    waiting_for_day = false;
}

void GameState::set_waiting_for_day(bool waiting) {
    std::lock_guard<std::mutex> lock(m);
    waiting_for_day = waiting;
}

bool GameState::is_waiting_for_day() {
    std::lock_guard<std::mutex> lock(m);
    return waiting_for_day;
}

GameTime GameState::get_time() {
    std::lock_guard<std::mutex> lock(m);
    return time;
}

void GameState::pass_out_entity(int id) {
    std::lock_guard<std::mutex> lock(m);
    entities[id].state = ENTITY_STATE_UNCONSCIOUS;
}

void GameState::update_entity_stats(int id, uint16_t hp, uint16_t energy, uint16_t gold,
                                    bool unconscious) {
    std::lock_guard<std::mutex> lock(m);
    entities[id].hp = static_cast<int>(hp);
    entities[id].energy = static_cast<int>(energy);
    entities[id].gold = static_cast<int>(gold);
    entities[id].state = unconscious ? ENTITY_STATE_UNCONSCIOUS : ENTITY_STATE_IDLE;
}

void GameState::add_chat_message(const std::string& message) {
    std::lock_guard<std::mutex> lock(m);
    chat_message = message;
}

std::string GameState::get_chat_message() {
    std::lock_guard<std::mutex> lock(m);
    return chat_message;
}

std::unordered_map<int, EntityRender> GameState::get_copy() {
    std::lock_guard<std::mutex> lock(m);
    return entities;
}

void GameState::update_world(const std::vector<EntityDTO>& world) {
    std::lock_guard<std::mutex> lock(m);
    entities.clear();
    for (const auto& entity: world) {
        const int render_id = entity.type == ENTITY_TYPE_NPC
                                      ? NPC_RENDER_ID_OFFSET + entity.entity_id
                                      : static_cast<int>(entity.entity_id);
        entities[render_id] = {static_cast<int>(entity.entity_id),
                               entity.type,
                               static_cast<int>(entity.pos_x),
                               static_cast<int>(entity.pos_y),
                               static_cast<int>(entity.hp),
                               static_cast<int>(entity.energy),
                               static_cast<int>(entity.gold),
                               direction_to_state(entity.direction),
                               entity.state};
    }
}
