#ifndef LOBBY_HANDLER_H
#define LOBBY_HANDLER_H

#include <cstdint>
#include <optional>
#include <string>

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
    GamesManager& games;
    Queue<ServerResponseDTO>& responses_queue;
    std::string player_name;

    std::optional<JoinedGame> create_game(const OperationDTO& operation);
    std::optional<JoinedGame> join_game(const OperationDTO& operation);
    std::optional<JoinedGame> load_game(const OperationDTO& operation);
    std::optional<JoinedGame> enter(GameSession& game, uint8_t action, std::vector<SkinLayerDTO> skin);
    void list_maps();
    void list_games();
    void respond_error(uint8_t domain, uint8_t action, const std::string& message);

public:
    LobbyHandler(GamesManager& games, Queue<ServerResponseDTO>& responses_queue);

    LobbyHandler(const LobbyHandler&) = delete;
    LobbyHandler& operator=(const LobbyHandler&) = delete;

    // Procesa un mensaje recibido en el lobby. Si el jugador entro a una partida, devuelve
    // la sesion y su player_id; si sigue en el lobby, devuelve std::nullopt.
    std::optional<JoinedGame> handle(const OperationDTO& operation);
};

#endif
