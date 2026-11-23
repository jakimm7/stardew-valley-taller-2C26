#ifndef LOBBY_HANDLER_H
#define LOBBY_HANDLER_H

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"

#include "game_session.h"
#include "games_manager.h"

// Solo interpreta los mensajes de SESSION_ADMIN
// Lo usa solo el receiver de esa conexion, desde su hilo.
class LobbyHandler {
private:
    using Action = std::function<EnterResult(const OperationDTO&)>;

    GamesManager& games;
    Queue<ServerResponseDTO>& outgoing;
    std::string player_name;
    std::unordered_map<uint8_t, Action> actions;

    EnterResult create_game(const OperationDTO& operation);
    EnterResult join_game(const OperationDTO& operation);
    EnterResult load_game(const OperationDTO& operation);
    // Si entro, devuelve la sesion y su player_id; si no, responde el error.
    EnterResult entered_or_fail(uint8_t action, const EnterResult& entered);
    EnterResult list_maps();
    EnterResult list_games();

    ServerResponseDTO ok_response(uint8_t action) const;
    // Responde el error al cliente. Devuelve un EnterResult sin sesion: sigue en el lobby.
    EnterResult fail_response(uint8_t action, const std::string& message);

public:
    LobbyHandler(GamesManager& games, Queue<ServerResponseDTO>& outgoing);

    LobbyHandler(const LobbyHandler&) = delete;
    LobbyHandler& operator=(const LobbyHandler&) = delete;

    // Procesa un mensaje recibido en el lobby. Si el jugador entro a una partida, devuelve
    // la sesion y su player_id; si sigue en el lobby, la sesion es nullptr.
    EnterResult handle(const OperationDTO& operation);
};

#endif
