#ifndef GAMES_MANAGER_H
#define GAMES_MANAGER_H

#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "../../common_src/dtos.h"
#include "../config/game_config.h"

#include "game_session.h"

constexpr char MAPS_DIR[] = "maps";
constexpr char MAP_EXTENSION[] = ".toml";
constexpr size_t MAX_MAPS = 256;

struct StoredGame {
    SaveHeader header;
    uint8_t map_id;
    std::map<std::string, std::vector<SkinLayerDTO>> players;
};

struct EnterResult {
    GameSession* session = nullptr;  // nullptr si no pudo entrar
    uint16_t player_id = 0;
    std::string error;
};

class GamesManager {
private:
    mutable std::mutex mutex;
    const GameConfig& config;
    std::mt19937 rng;
    std::map<uint16_t, std::unique_ptr<GameSession>> games;
    std::map<uint16_t, StoredGame> stored_games;
    std::map<uint16_t, std::string> closing;
    std::deque<ServerMap> maps;
    uint16_t next_game_id;

    std::string generate_join_code();
    bool join_code_in_use_locked(const std::string& join_code) const;
    GameSession* find_by_join_code_locked(const std::string& join_code);
    GameSession* find_by_id_locked(uint16_t game_id);
    GameSession& create_game_locked(uint16_t game_id, const std::string& name, uint8_t map_id,
                                    const std::string& join_code, bool multiplayer);
    GameSession& activate_stored_locked(uint16_t game_id);
    void index_saved_games();
    void load_maps();
    std::optional<uint8_t> find_map(const std::string& map_file) const;
    // Mete al jugador en la partida. Se llama con el mutex tomado.
    EnterResult enter_locked(GameSession* game, uint8_t action, const std::string& player_name,
                             const std::vector<SkinLayerDTO>& skin,
                             Queue<ServerResponseDTO>& outgoing);

public:
    explicit GamesManager(const GameConfig& cfg);

    GamesManager(const GamesManager&) = delete;
    GamesManager& operator=(const GamesManager&) = delete;

    bool is_valid_map(uint8_t map_id) const;

    std::vector<MapInfoDTO> list_maps();
    std::vector<GameInfoDTO> list_games(const std::string& player_name);

    // Buscan o crean la partida y meten al jugador sin soltar el mutex, para que
    // release_if_empty no pueda destruirla en el medio.
    EnterResult create_and_enter(const std::string& game_name, uint8_t map_id,
                                 const std::string& player_name,
                                 const std::vector<SkinLayerDTO>& skin,
                                 Queue<ServerResponseDTO>& outgoing);
    EnterResult join_and_enter(const std::string& join_code, const std::string& player_name,
                               const std::vector<SkinLayerDTO>& skin,
                               Queue<ServerResponseDTO>& outgoing);
    EnterResult load_and_enter(uint16_t game_id, const std::string& player_name,
                               Queue<ServerResponseDTO>& outgoing);

    // Si la partida quedo sin conectados, la frena (guardado final) y la pasa a stored_games.
    void release_if_empty(uint16_t game_id);

    void stop_all();
    ~GamesManager();
};

#endif
