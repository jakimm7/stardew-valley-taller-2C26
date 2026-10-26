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
  entities[id] = {id, x, y, direction_to_state(direction)};
}

void GameState::update_world(const std::vector<EntityDTO>& world) {
  std::lock_guard<std::mutex> lock(m);
  entities.clear();
  for (const auto& entity : world) {
    entities[static_cast<int>(entity.entity_id)] = {
        static_cast<int>(entity.entity_id), static_cast<int>(entity.pos_x),
        static_cast<int>(entity.pos_y), direction_to_state(entity.direction)};
  }
}

std::unordered_map<int, EntityRender> GameState::get_copy() {
  std::lock_guard<std::mutex> lock(m);
  return entities;
}
