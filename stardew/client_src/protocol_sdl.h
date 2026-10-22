#ifndef STARDEW_PROTOCOL_SDL_H
#define STARDEW_PROTOCOL_SDL_H

#include <optional>
#include <vector>

#include "../common_src/dtos.h"
#include "../common_src/protocol.h"
#include "../common_src/protocol_constants.h"
#include "../common_src/socket.h"

class ProtocolSdl {
 private:
  Protocol protocol;

 public:
  explicit ProtocolSdl(Socket&& socket);

  void send_movement(uint8_t direction);
  std::optional<std::vector<EntityDTO>> receive_world_state();
};

#endif  // STARDEW_PROTOCOL_SDL_H
