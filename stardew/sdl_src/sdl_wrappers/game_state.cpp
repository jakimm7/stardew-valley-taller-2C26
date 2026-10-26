#include "game_state.h"

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

std::string GameState::direction_to_state(uint8_t direction) {
  switch (direction) {
    case DOWN:
      return "down";
    case RIGHT:
      return "right";
    case UP:
      return "up";
    case LEFT:
      return "left";
    default:
      return "down";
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
