#ifndef GAME_SESSION_H
#define GAME_SESSION_H

#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>

#include "../../common_src/dtos.h"
#include "../../common_src/player_operation.h"
#include "../../common_src/queue.h"
#include "../../common_src/world_map.h"
#include "../config/game_config.h"
#include "../game/game_loop.h"
#include "../game/zone_layout.h"

#include "clients_manager.h"

struct ServerMap {
    std::string file;
    std::string name;
    std::string data;
    WorldMap world;
    ZoneLayout zones;
};

struct Member {
    std::vector<SkinLayerDTO> skin;
    std::optional<uint16_t> connection_id;
};

struct JoinResult {
    bool accepted;
    uint16_t player_id;
    std::string error;
};

class GameSession {
private:
    const uint16_t game_id;
    const std::string name;
    const uint8_t map_id;
    const ServerMap& map;
    const std::string join_code;
    const uint8_t max_players;

    std::mutex mutex;
    bool multiplayer;
    uint16_t next_player_id;
    std::map<std::string, Member> members;

    Queue<PlayerOperation> commands;
    ClientsManager clients;
    GameSaver saver;
    GameLoop loop;

    size_t connected_count() const;

public:
    GameSession(uint16_t game_id, const std::string& name, uint8_t map_id,
                const ServerMap& map, const std::string& join_code, bool multiplayer,
                const GameConfig& cfg);

    GameSession(const GameSession&) = delete;
    GameSession& operator=(const GameSession&) = delete;

    JoinResult add_player(const std::string& player_name, std::vector<SkinLayerDTO> skin, uint8_t action,
                          Queue<ServerResponseDTO>& client_queue);
    void remove_player(uint16_t player_id);
    void push_command(const PlayerOperation& operation);

    std::string enable_multiplayer();
    bool is_multiplayer();
    bool has_known_player(const std::string& player_name);
    const std::string& get_join_code() const { return join_code; }
    uint16_t get_id() const { return game_id; }
    GameInfoDTO get_info(const std::string& player_name);

    bool has_connected_players();
    SaveHeader get_header();
    uint8_t get_map_id() const { return map_id; }
    std::map<std::string, std::vector<SkinLayerDTO>> get_member_skins();

    ~GameSession();
};

#endif
