#include "game_state.h"

#include "../../common_src/protocol_constants.h"

void GameState::update_entity(int id, int x, int y, const std::string& state) {
  std::lock_guard<std::mutex> lock(m);
  entities[id] = {id, x, y, state};
}

void GameState::update_world(const std::vector<EntityDTO>& world) {
  std::lock_guard<std::mutex> lock(m);
  entities.clear();
  for (const auto& entity : world) {
    entities[static_cast<int>(entity.entity_id)] = {
        static_cast<int>(entity.entity_id), static_cast<int>(entity.pos_x),
        static_cast<int>(entity.pos_y),
        entity.direction == Protocol_constants::LEFT ? "left" : "right"};
  }
}

std::unordered_map<int, EntityRender> GameState::get_copy() {
  std::lock_guard<std::mutex> lock(m);
  return entities;
}
