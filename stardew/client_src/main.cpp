#include <iostream>
#include <string>

#include "../common_src/protocol_constants.h"
#include "../sdl_src/sdl_wrappers/game.h"

using namespace Protocol_constants;

static uint16_t enter_game(ClientProtocol& protocol, const OperationDTO& request) {
  protocol.send_operation(request);
  while (true) {
    ServerResponseDTO response = protocol.receive_operation_response();
    if (response.domain == SESSION_ADMIN && response.action == request.action) {
      if (response.status != STATUS_OK)
        throw std::runtime_error(response.message);
      return response.actor_id;
    }
  }
}

int main(int argc, char* argv[]) {
  if (argc != 6) {
    std::cerr << "Uso: " << argv[0] << " <host> <puerto> crear <partida> <jugador>\n"
              << "     " << argv[0] << " <host> <puerto> unirse <codigo> <jugador>\n";
    return 1;
  }
  std::string mode = argv[3];
  OperationDTO request{.domain = SESSION_ADMIN, .player_name = argv[5]};
  if (mode == "crear") {
    request.action = CREATE_GAME;
    request.game_name = argv[4];
  } else {
    request.action = JOIN_GAME;
    request.join_code = argv[4];
  }

  try {
    Socket socket(argv[1], argv[2]);
    ClientProtocol protocol(std::move(socket));
    const int player_id = static_cast<int>(enter_game(protocol, request));

    Game game(player_id, protocol);
    game.execute();
  } catch (const std::exception& error) {
    std::cerr << "Error del cliente: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
