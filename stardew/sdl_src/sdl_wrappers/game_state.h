#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"

struct EntityRender {
  int id;
  int x;
  int y;
  std::string state;
};

class GameState {
 private:
  std::unordered_map<int, EntityRender> entities;
  std::mutex m;

 public:
  // Llamado por el HILO DE RED cuando recibe datos del server
  void update_entity(int id, int x, int y, const std::string& state);

  // Actualiza el estado del mundo con la lista de entidades
  void update_world(const std::vector<EntityDTO>& world);

  // Llamado por el HILO PRINCIPAL para dibujar
  std::unordered_map<int, EntityRender> get_copy();
};

#endif
