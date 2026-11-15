#ifndef LOBBY_HANDLER_H
#define LOBBY_HANDLER_H

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"

#include "game_session.h"
#include "games_manager.h"

struct JoinedGame {
    GameSession* session;
    uint16_t player_id;
};

// Solo interpreta los mensajes de SESSION_ADMIN
// Lo usa solo el receiver de esa conexion, desde su hilo.
class LobbyHandler {
private:
    using Action = std::function<std::optional<JoinedGame>(const OperationDTO&)>;

    GamesManager& games;
    Queue<ServerResponseDTO>& responses_queue;
    std::string player_name;
    std::unordered_map<uint8_t, Action> actions;

    std::optional<JoinedGame> create_game(const OperationDTO& operation);
    std::optional<JoinedGame> join_game(const OperationDTO& operation);
    std::optional<JoinedGame> load_game(const OperationDTO& operation);
    // Si entro, devuelve la sesion y su player_id; si no, responde el error.
    std::optional<JoinedGame> joined_or_fail(uint8_t action, const EnterResult& entered);
    std::optional<JoinedGame> list_maps();
    std::optional<JoinedGame> list_games();

    ServerResponseDTO ok_response(uint8_t action) const;
    // Responde el error al cliente. Devuelve nullopt porque el jugador sigue en el lobby.
    std::optional<JoinedGame> fail_response(uint8_t action, const std::string& message);

public:
    LobbyHandler(GamesManager& games, Queue<ServerResponseDTO>& responses_queue);

    LobbyHandler(const LobbyHandler&) = delete;
    LobbyHandler& operator=(const LobbyHandler&) = delete;

    // Procesa un mensaje recibido en el lobby. Si el jugador entro a una partida, devuelve
    // la sesion y su player_id; si sigue en el lobby, devuelve std::nullopt.
    std::optional<JoinedGame> handle(const OperationDTO& operation);
};

#endif
