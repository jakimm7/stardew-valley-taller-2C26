#include "game_session.h"

#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;

GameSession::GameSession(uint16_t game_id, const std::string& name, uint8_t map_id,
           const std::string& join_code, const GameConfig& cfg)
    : game_id(game_id),
      name(name),
      map_id(map_id),
      join_code(join_code),
      max_players(cfg.server.max_players),
      multiplayer(false),
      next_player_id(0),
      connected_players(0),
      loop(commands, clients, cfg) {
    loop.start();
}

std::optional<uint16_t> GameSession::add_player(const std::string& player_name, uint8_t action,
                                         Queue<ServerResponseDTO>& client_queue) {
    std::lock_guard<std::mutex> lock(mutex);
    if (connected_players >= max_players)
        return std::nullopt;

    uint16_t player_id = next_player_id++;
    connected_players++;

    ServerResponseDTO response{};
    response.domain = SESION_ADMIN;
    response.action = action;
    response.status = STATUS_OK;
    response.actor_id = player_id;
    response.target_id = game_id;
    response.map_id = map_id;
    client_queue.push(response);

    clients.add_client_queue(player_id, client_queue);
    commands.push(PlayerOperation{player_id, OperationDTO{.domain = SESION_ADMIN,
                                                          .action = action,
                                                          .player_name = player_name}});
    return player_id;
}

void GameSession::remove_player(uint16_t player_id) {
    std::lock_guard<std::mutex> lock(mutex);
    connected_players--;

    clients.remove_client_queue(player_id);
    try {
        commands.push(PlayerOperation{player_id, OperationDTO{.domain = SETTINGS,
                                                              .action = EXIT_GAME}});
    } catch (const ClosedQueue&) {
    }
}

void GameSession::push_command(const PlayerOperation& operation) {
    commands.push(operation);
}

std::string GameSession::enable_multiplayer() {
    std::lock_guard<std::mutex> lock(mutex);
    multiplayer = true;
    return join_code;
}

bool GameSession::is_multiplayer() {
    std::lock_guard<std::mutex> lock(mutex);
    return multiplayer;
}

GameInfoDTO GameSession::get_info() {
    std::lock_guard<std::mutex> lock(mutex);
    return GameInfoDTO{.game_id = game_id, .game_name = name, .players_count = connected_players};
}

GameSession::~GameSession() {
    loop.stop();
    commands.close();
    loop.join();
}
