#ifndef GAME_MONITOR_H
#define GAME_MONITOR_H

#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "../common_src/dtos.h"
#include "../common_src/queue.h"  // Usamos tu propia clase Queue

class GameMonitor {
 private:
  std::vector<EntityDTO> world;
  // El monitor ahora guarda COLAS, no hilos ni clientes.
  std::map<uint16_t, std::shared_ptr<Queue<std::vector<EntityDTO>>>>
      client_queues;

  std::mutex m;
  uint16_t next_player_id;

 public:
  GameMonitor();

  // Recibe una cola y devuelve el ID asignado
  uint16_t add_player(std::shared_ptr<Queue<std::vector<EntityDTO>>> queue);
  void remove_player(uint16_t player_id);
  void apply_movement(uint16_t player_id, uint8_t direction);

  // Le "empuja" la foto del mundo a todas las colas
  void broadcast_world();
};

#endif
