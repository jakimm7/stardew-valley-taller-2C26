#include "game_state.h"

void GameState::update_entity(int id, int x, int y, const std::string& state) {
  std::lock_guard<std::mutex> lock(m);
  entities[id] = {id, x, y, state};
}

void GameState::update_world(const std::vector<EntityDTO>& world) {
  std::lock_guard<std::mutex> lock(m);
  entities.clear();
  for (const auto& entity : world) {
    entities[static_cast<int>(entity.id)] = {
        static_cast<int>(entity.id), static_cast<int>(entity.x),
        static_cast<int>(entity.y), entity.facing_left ? "left" : "right"};
  }
}

std::unordered_map<int, EntityRender> GameState::get_copy() {
  std::lock_guard<std::mutex> lock(m);
  return entities;
}
