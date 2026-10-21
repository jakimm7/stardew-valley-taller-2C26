#include "game_state.h"

void GameState::update_entity(int id, int x, int y, const std::string& state) {
  std::lock_guard<std::mutex> lock(m);
  entities[id] = {id, x, y, state};
}

std::unordered_map<int, EntityRender> GameState::get_copy() {
  std::lock_guard<std::mutex> lock(m);
  return entities;
}
