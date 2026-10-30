#ifndef OUTPUT_HANDLER_H_
#define OUTPUT_HANDLER_H_

#include <SDL2pp/SDL2pp.hh>
#include <atomic>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "game_state.h"

class OutputHandler {
 private:
  int my_id;
  SDL2pp::Window& window;
  std::atomic<bool>& running;
  Queue<ServerResponseDTO>& incoming;
  GameState& game_state;
  std::unordered_map<uint8_t, std::function<void(const ServerResponseDTO&)>>
      domain_handlers;

  void set_title(const ServerResponseDTO& response) const;

 public:
  OutputHandler(int id_jugador, SDL2pp::Window& window,
                std::atomic<bool>& running, Queue<ServerResponseDTO>& incoming,
                GameState& game_state);

  void process_messages();
};

#endif
