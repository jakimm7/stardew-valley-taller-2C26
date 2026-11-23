#include "game_session.h"

#include "../../common_src/protocol_constants.h"
#include "../../common_src/responses_msg.h"

using namespace Protocol_constants;
using namespace ResponsesMsg;

GameSession::GameSession(uint16_t game_id, const std::string& name, uint8_t map_id,
                         const ServerMap& map, const std::string& join_code, bool multiplayer,
                         const GameConfig& cfg):
        game_id(game_id),
        name(name),
        map_id(map_id),
        map(map),
        join_code(join_code),
        max_players(cfg.server.max_players),
        multiplayer(multiplayer),
        next_player_id(0),
        saver(SaveHeader{join_code, name, map.file, multiplayer}),
        loop(incoming, clients, cfg, saver, map.world, map.zones) {
    if (std::optional<WorldSave> save = saver.load()) {
        for (const PlayerSave& player: save->players)
            members[player.name] = Member{player.skin, std::nullopt};
        loop.load_save(*save);
    }
    loop.start();
}

size_t GameSession::connected_count() const {
    size_t count = 0;
    for (const auto& [player_name, member]: members) {
        if (member.connection_id)
            count++;
    }
    return count;
}

JoinResult GameSession::add_player(const std::string& player_name, std::vector<SkinLayerDTO> skin,
                                   uint8_t action, Queue<ServerResponseDTO>& outgoing) {
    std::lock_guard<std::mutex> lock(mutex);
    if (connected_count() >= max_players)
        return JoinResult{false, 0, "La partida esta llena"};

    auto it = members.find(player_name);
    if (it != members.end() && it->second.connection_id)
        return JoinResult{false, 0, "Ya hay un jugador conectado con ese nombre"};

    if (action == LOAD_GAME) {
        if (it == members.end()) {
            return {false, 0, PLAYER_NOT_IN_GAME};
        }
        skin = it->second.skin;
    } else {
        if (it != members.end()) {
            return {false, 0, NAME_ALREADY_USED};
        }
        it = members.emplace(player_name, Member{skin, std::nullopt}).first;
    }

    uint16_t player_id = next_player_id++;
    it->second.connection_id = player_id;

    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = action;
    response.status = STATUS_OK;
    response.actor_id = player_id;
    response.target_id = game_id;
    response.map_id = map_id;
    response.skin = skin;
    response.map_data = map.data;
    outgoing.push(response);

    clients.add_client_queue(player_id, outgoing);
    incoming.push(PlayerOperation{player_id, OperationDTO{.domain = SESSION_ADMIN,
                                                          .action = action,
                                                          .player_name = player_name,
                                                          .skin = skin}});
    return JoinResult{true, player_id, ""};
}

void GameSession::remove_player(uint16_t player_id) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto& [player_name, member]: members) {
        if (member.connection_id == player_id)
            member.connection_id.reset();
    }
    clients.remove_client_queue(player_id);
    try {
        incoming.push(PlayerOperation{player_id, OperationDTO{
                                                         .domain = SETTINGS,
                                                         .action = EXIT_GAME,
                                                 }});
    } catch (const ClosedQueue&) {}
}

void GameSession::push_command(const PlayerOperation& operation) { incoming.push(operation); }

std::string GameSession::enable_multiplayer() {
    std::lock_guard<std::mutex> lock(mutex);
    if (!multiplayer) {
        multiplayer = true;
        incoming.push(PlayerOperation{0, OperationDTO{.domain = SETTINGS, .action = MULTIPLAYER}});
    }
    return join_code;
}

bool GameSession::is_multiplayer() {
    std::lock_guard<std::mutex> lock(mutex);
    return multiplayer;
}

bool GameSession::has_known_player(const std::string& player_name) {
    std::lock_guard<std::mutex> lock(mutex);
    return members.contains(player_name);
}

GameInfoDTO GameSession::get_info(const std::string& player_name) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<SkinLayerDTO> player_skin;
    auto it = members.find(player_name);
    if (it != members.end()) {
        player_skin = it->second.skin;
    }

    return GameInfoDTO{
            .game_id = game_id,
            .game_name = name,
            .players_count = static_cast<uint8_t>(connected_count()),
            .char_name = player_name,
            .skin = player_skin,
            .is_multiplayer = multiplayer,
    };
}

bool GameSession::has_connected_players() {
    std::lock_guard<std::mutex> lock(mutex);
    return connected_count() > 0;
}

SaveHeader GameSession::get_header() {
    std::lock_guard<std::mutex> lock(mutex);
    return SaveHeader{join_code, name, map.file, multiplayer};
}

std::map<std::string, std::vector<SkinLayerDTO>> GameSession::get_member_skins() {
    std::lock_guard<std::mutex> lock(mutex);
    std::map<std::string, std::vector<SkinLayerDTO>> skins;
    for (const auto& [player_name, member]: members) skins[player_name] = member.skin;
    return skins;
}

GameSession::~GameSession() {
    loop.stop();
    incoming.close();
    loop.join();
}
