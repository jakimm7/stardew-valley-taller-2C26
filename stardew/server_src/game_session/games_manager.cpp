#include "games_manager.h"

#include <utility>

constexpr char JOIN_CODE_ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
constexpr size_t JOIN_CODE_ALPHABET_SIZE = sizeof(JOIN_CODE_ALPHABET) - 1;
constexpr size_t JOIN_CODE_LENGTH = 6;

GamesManager::GamesManager(const GameConfig& cfg):
        config(cfg), rng(std::random_device{}()), next_game_id(0) {}

std::string GamesManager::generate_join_code() {
    std::uniform_int_distribution<size_t> char_dist(0, JOIN_CODE_ALPHABET_SIZE - 1);
    std::string code;
    do {
        code.clear();
        for (size_t i = 0; i < JOIN_CODE_LENGTH; i++)
            code.push_back(JOIN_CODE_ALPHABET[char_dist(rng)]);
    } while (find_by_join_code_locked(code) != nullptr);
    return code;
}

bool GamesManager::is_valid_map(uint8_t map_id) const { return map_id < config.server.maps.size(); }

GameSession& GamesManager::create_game(const std::string& name, uint8_t map_id) {
    std::lock_guard<std::mutex> lock(mutex);
    uint16_t game_id = next_game_id++;
    auto game = std::make_unique<GameSession>(game_id, name, map_id, generate_join_code(), config);
    GameSession& created = *game;
    games.emplace(game_id, std::move(game));
    return created;
}

GameSession* GamesManager::find_by_join_code_locked(const std::string& join_code) {
    for (auto& [id, game]: games) {
        if (game->get_join_code() == join_code)
            return game.get();
    }
    return nullptr;
}

GameSession* GamesManager::find_by_join_code(const std::string& join_code) {
    std::lock_guard<std::mutex> lock(mutex);
    return find_by_join_code_locked(join_code);
}

std::vector<MapInfoDTO> GamesManager::list_maps() const {
    std::vector<MapInfoDTO> maps;
    for (size_t i = 0; i < config.server.maps.size(); i++)
        maps.push_back(
                MapInfoDTO{.map_id = static_cast<uint8_t>(i), .name = config.server.maps[i]});
    return maps;
}

GameSession* GamesManager::find_by_id(uint16_t game_id) {
    std::lock_guard<std::mutex> lock(mutex);
    auto it = games.find(game_id);
    return it != games.end() ? it->second.get() : nullptr;
}

std::vector<GameInfoDTO> GamesManager::list_games(const std::string& player_name) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<GameInfoDTO> infos;
    for (auto& [id, game]: games) {
        if (game->has_known_player(player_name))
            infos.push_back(game->get_info(player_name));
    }
    return infos;
}

void GamesManager::stop_all() {
    std::lock_guard<std::mutex> lock(mutex);
    games.clear();
}

GamesManager::~GamesManager() { stop_all(); }
