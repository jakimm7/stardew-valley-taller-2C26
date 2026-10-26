#include <iostream>

#include "../sdl_src/sdl_wrappers/game.h"

int main() {
  try {
    Socket socket("127.0.0.1", "8080");
    ProtocolSdl protocol(std::move(socket));
    const int player_id = static_cast<int>(protocol.receive_player_id());

    Game game(player_id, protocol);
    game.execute();
  } catch (const std::exception& error) {
    std::cerr << "Error del cliente: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
