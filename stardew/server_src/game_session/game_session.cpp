#include "game_session.h"

#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;

GameSession::GameSession(uint16_t game_id, const std::string& name, uint8_t map_id,
                         const std::string& join_code, const GameConfig& cfg):
        game_id(game_id),
        name(name),
        map_id(map_id),
        join_code(join_code),
        max_players(cfg.server.max_players),
        multiplayer(false),
        next_player_id(0),
        loop(commands, clients, cfg) {
    loop.start();
}

JoinResult GameSession::add_player(const std::string& player_name, std::vector<SkinLayerDTO> skin, uint8_t action,
                                   Queue<ServerResponseDTO>& client_queue) {
    std::lock_guard<std::mutex> lock(mutex);
    if (connected_players.size() >= max_players)
        return JoinResult{false, 0, "La partida esta llena"};
    for (const auto& [id, connected_name]: connected_players) {
        if (connected_name == player_name)
            return JoinResult{false, 0, "Ya hay un jugador conectado con ese nombre"};
    }

    auto it = known_players.find(player_name);
    if (action == LOAD_GAME) {
        if (it == known_players.end()) {
            return {false, 0, "El jugador no pertenece a esta partida"};
        }
        skin = it->second;
    } else {
        if (it != known_players.end()) {
            return {false, 0, "Ese nombre ya esta registrado en esta partida"};
        }
        known_players[player_name] = skin;
    }

    uint16_t player_id = next_player_id++;
    connected_players.emplace(player_id, player_name);

    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = action;
    response.status = STATUS_OK;
    response.actor_id = player_id;
    response.target_id = game_id;
    response.map_id = map_id;
    client_queue.push(response);

    clients.add_client_queue(player_id, client_queue);
    commands.push(PlayerOperation{player_id, OperationDTO{.domain = SESSION_ADMIN,
                                                          .action = action,
                                                          .skin = skin,
                                                          .player_name = player_name}});
    return JoinResult{true, player_id, ""};
}

void GameSession::remove_player(uint16_t player_id) {
    std::lock_guard<std::mutex> lock(mutex);
    connected_players.erase(player_id);
    clients.remove_client_queue(player_id);
    try {
        commands.push(PlayerOperation{player_id, OperationDTO{
                                                         .domain = SETTINGS,
                                                         .action = EXIT_GAME,
                                                 }});
    } catch (const ClosedQueue&) {}
}

void GameSession::push_command(const PlayerOperation& operation) { commands.push(operation); }

std::string GameSession::enable_multiplayer() {
    std::lock_guard<std::mutex> lock(mutex);
    multiplayer = true;
    return join_code;
}

bool GameSession::is_multiplayer() {
    std::lock_guard<std::mutex> lock(mutex);
    return multiplayer;
}

bool GameSession::has_known_player(const std::string& player_name) {
    std::lock_guard<std::mutex> lock(mutex);
    return known_players.contains(player_name);
}

GameInfoDTO GameSession::get_info(const std::string& player_name) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<SkinLayerDTO> player_skin;
    auto it = known_players.find(player_name);
    if (it != known_players.end()) {
        player_skin = it->second;
    }

    return GameInfoDTO{
            .game_id = game_id,
            .game_name = name,
            .players_count = static_cast<uint8_t>(connected_players.size()),
            .char_name = player_name,
            .skin = player_skin,
            .is_multiplayer = multiplayer,
    };
}

GameSession::~GameSession() {
    loop.stop();
    commands.close();
    loop.join();
}
