#include "game_monitor.h"

#include <algorithm>

#include "../common_src/protocol_constants.h"

constexpr int STEP = 8;

GameMonitor::GameMonitor() : next_player_id(1) {}

uint16_t GameMonitor::add_player(
    std::shared_ptr<Queue<std::vector<EntityDTO>>> queue) {
  std::lock_guard<std::mutex> lock(m);
  uint16_t id = next_player_id++;

  client_queues[id] = queue;

  uint16_t spawn_x = static_cast<uint16_t>(50 + ((id * 70) % 700));
  uint16_t spawn_y = static_cast<uint16_t>(50 + ((id * 50) % 500));
  world.push_back({id, spawn_x, spawn_y, false});

  return id;
}

void GameMonitor::remove_player(uint16_t player_id) {
  std::lock_guard<std::mutex> lock(m);

  client_queues.erase(player_id);

  world.erase(std::remove_if(world.begin(), world.end(),
                             [player_id](const EntityDTO& entity) {
                               return entity.id == player_id;
                             }),
              world.end());
}

void GameMonitor::apply_movement(uint16_t player_id, uint8_t direction) {
  std::lock_guard<std::mutex> lock(m);

  auto player = std::find_if(
      world.begin(), world.end(),
      [player_id](const EntityDTO& entity) { return entity.id == player_id; });

  if (player == world.end()) return;

  switch (direction) {
    case Protocol_constants::UP:
      player->y = player->y >= STEP ? player->y - STEP : 0;
      break;
    case Protocol_constants::DOWN:
      player->y = std::min<uint16_t>(550, player->y + STEP);
      break;
    case Protocol_constants::RIGHT:
      player->x = std::min<uint16_t>(750, player->x + STEP);
      player->facing_left = false;
      break;
    case Protocol_constants::LEFT:
      player->x = player->x >= STEP ? player->x - STEP : 0;
      player->facing_left = true;
      break;
  }
}

void GameMonitor::broadcast_world() {
  std::lock_guard<std::mutex> lock(m);

  for (auto& [id, queue] : client_queues) {
    queue->push(world);
  }
}
