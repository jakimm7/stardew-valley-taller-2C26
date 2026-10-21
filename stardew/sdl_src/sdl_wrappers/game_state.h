#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <mutex>
#include <unordered_map>

#include "../../common_src/entity.h"

class GameState {
 private:
  std::unordered_map<int, EntityRender> entities;
  std::mutex m;

 public:
  // Llamado por el HILO DE RED cuando recibe datos del server
  void update_entity(int id, int x, int y, const std::string& state);

  // Llamado por el HILO PRINCIPAL para dibujar
  std::unordered_map<int, EntityRender> get_copy();
};

#endif
