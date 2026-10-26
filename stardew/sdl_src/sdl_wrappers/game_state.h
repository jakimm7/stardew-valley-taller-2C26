#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"

class GameState {
 private:
  std::unordered_map<int, EntityRender> entities;
  std::mutex m;
  std::string direction_to_state(uint8_t direction);

 public:
  // Llamado por el HILO DE RED cuando recibe datos del server
  void update_entity(int id, int x, int y, uint8_t direction);

  // Actualiza el estado del mundo con la lista de entidades
  void update_world(const std::vector<EntityDTO>& world);

  // Llamado por el HILO PRINCIPAL para dibujar
  std::unordered_map<int, EntityRender> get_copy();
};

#endif
