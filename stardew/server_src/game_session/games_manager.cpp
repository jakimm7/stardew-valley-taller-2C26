#include "games_manager.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "../../common_src/map_validator.h"
#include "../../common_src/protocol_constants.h"
#include "../../common_src/responses_msg.h"
#include "../../common_src/world_map_io.h"

using namespace Protocol_constants;
using namespace ResponsesMsg;

constexpr char JOIN_CODE_ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
constexpr size_t JOIN_CODE_ALPHABET_SIZE = sizeof(JOIN_CODE_ALPHABET) - 1;
constexpr size_t JOIN_CODE_LENGTH = 6;

GamesManager::GamesManager(const GameConfig& cfg):
        config(cfg), rng(std::random_device{}()), next_game_id(0) {
    load_maps();
    index_saved_games();
}

void GamesManager::load_maps() {
    std::vector<std::filesystem::path> files;
    std::error_code ec;
    for (const auto& entry: std::filesystem::directory_iterator(MAPS_DIR, ec)) {
        if (entry.path().extension() == MAP_EXTENSION)
            files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());

    for (const std::filesystem::path& path: files) {
        if (find_map(path.filename().string()))
            continue;
        if (maps.size() >= MAX_MAPS) {
            std::cerr << "Hay mas de " << MAX_MAPS << " mapas, se ignora " << path << "\n";
            continue;
        }
        std::ifstream file(path);
        std::stringstream content;
        content << file.rdbuf();
        try {
            WorldMap world = WorldMapIO::load_from_string(content.str());
            const auto errors = MapValidator(world).validate_rules();
            if (!errors.empty()) {
                std::cerr << "Se ignora el mapa " << path << " por errores de validacion.\n";
                for (const std::string& err: errors) {
                    std::cerr << "  - " << err << "\n";
                }
                continue;
            }

            std::string map_name = world.get_name();
            ZoneLayout zones(world);
            maps.push_back(ServerMap{path.filename().string(), std::move(map_name), content.str(),
                                     std::move(world), zones});
        } catch (const std::exception& e) {
            std::cerr << "Se ignora el mapa " << path << ": " << e.what() << "\n";
        }
    }
    if (maps.empty())
        throw std::runtime_error(std::string("no hay ningun mapa valido en ") + MAPS_DIR);
}

std::optional<uint8_t> GamesManager::find_map(const std::string& map_file) const {
    for (size_t i = 0; i < maps.size(); i++) {
        if (maps[i].file == map_file)
            return static_cast<uint8_t>(i);
    }
    return std::nullopt;
}

void GamesManager::index_saved_games() {
    std::error_code ec;
    for (const auto& entry: std::filesystem::directory_iterator(SAVES_DIR, ec)) {
        if (entry.path().extension() != SAVE_EXTENSION)
            continue;

        std::optional<SaveHeader> header = GameSaver::read_header(entry.path().string());
        std::optional<uint8_t> map_id = header ? find_map(header->map_file) : std::nullopt;
        if (!map_id || join_code_in_use_locked(header->join_code)) {
            std::cerr << "Se ignora el guardado " << entry.path() << "\n";
            continue;
        }

        std::optional<WorldSave> save = GameSaver(*header).load();
        if (!save) {
            std::cerr << "Se ignora el guardado " << entry.path() << "\n";
            continue;
        }

        StoredGame stored{*header, *map_id, {}};
        for (const PlayerSave& player: save->players) stored.players[player.name] = player.skin;
        stored_games.emplace(next_game_id++, std::move(stored));
    }
}

GameSession& GamesManager::create_game_locked(uint16_t game_id, const std::string& name,
                                              uint8_t map_id, const std::string& join_code,
                                              bool multiplayer) {
    auto game = std::make_unique<GameSession>(game_id, name, map_id, maps.at(map_id), join_code,
                                              multiplayer, config);
    GameSession& created = *game;
    games.emplace(game_id, std::move(game));
    return created;
}

GameSession& GamesManager::activate_stored_locked(uint16_t game_id) {
    auto it = stored_games.find(game_id);
    const SaveHeader header = it->second.header;
    const uint8_t map_id = it->second.map_id;
    stored_games.erase(it);
    return create_game_locked(game_id, header.name, map_id, header.join_code, header.multiplayer);
}

std::string GamesManager::generate_join_code() {
    std::uniform_int_distribution<size_t> char_dist(0, JOIN_CODE_ALPHABET_SIZE - 1);
    std::string code;
    do {
        code.clear();
        for (size_t i = 0; i < JOIN_CODE_LENGTH; i++)
            code.push_back(JOIN_CODE_ALPHABET[char_dist(rng)]);
    } while (join_code_in_use_locked(code) || std::filesystem::exists(GameSaver::path_for(code)));
    return code;
}

bool GamesManager::is_valid_map(uint8_t map_id) const {
    std::lock_guard<std::mutex> lock(mutex);
    return map_id < maps.size();
}

bool GamesManager::join_code_in_use_locked(const std::string& join_code) const {
    for (const auto& [id, game]: games) {
        if (game->get_join_code() == join_code)
            return true;
    }
    for (const auto& [id, stored]: stored_games) {
        if (stored.header.join_code == join_code)
            return true;
    }
    for (const auto& [id, code]: closing) {
        if (code == join_code)
            return true;
    }
    return false;
}

GameSession* GamesManager::find_by_join_code_locked(const std::string& join_code) {
    for (auto& [id, game]: games) {
        if (game->get_join_code() == join_code)
            return game.get();
    }
    for (auto& [id, stored]: stored_games) {
        if (stored.header.join_code == join_code)
            return &activate_stored_locked(id);
    }
    return nullptr;
}

std::vector<MapInfoDTO> GamesManager::list_maps() {
    std::lock_guard<std::mutex> lock(mutex);
    load_maps();
    std::vector<MapInfoDTO> infos;
    for (size_t i = 0; i < maps.size(); i++)
        infos.push_back(MapInfoDTO{.map_id = static_cast<uint8_t>(i), .name = maps[i].name});
    return infos;
}

GameSession* GamesManager::find_by_id_locked(uint16_t game_id) {
    auto it = games.find(game_id);
    if (it != games.end())
        return it->second.get();
    if (stored_games.contains(game_id))
        return &activate_stored_locked(game_id);
    return nullptr;
}

std::vector<GameInfoDTO> GamesManager::list_games(const std::string& player_name) {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<GameInfoDTO> infos;
    for (auto& [id, game]: games) {
        if (game->has_known_player(player_name))
            infos.push_back(game->get_info(player_name));
    }
    for (const auto& [id, stored]: stored_games) {
        auto player = stored.players.find(player_name);
        if (player == stored.players.end())
            continue;
        infos.push_back(GameInfoDTO{
                .game_id = id,
                .game_name = stored.header.name,
                .players_count = 0,
                .char_name = player_name,
                .skin = player->second,
                .is_multiplayer = stored.header.multiplayer,
        });
    }
    return infos;
}

EnterResult GamesManager::enter_locked(GameSession* game, uint8_t action,
                                       const std::string& player_name,
                                       const std::vector<SkinLayerDTO>& skin,
                                       Queue<ServerResponseDTO>& outgoing) {
    JoinResult result = game->add_player(player_name, skin, action, outgoing);
    if (!result.accepted)
        return EnterResult{.error = result.error};
    return EnterResult{.session = game, .player_id = result.player_id, .error = ""};
}

EnterResult GamesManager::create_and_enter(const std::string& game_name, uint8_t map_id,
                                           const std::string& player_name,
                                           const std::vector<SkinLayerDTO>& skin,
                                           Queue<ServerResponseDTO>& outgoing) {
    std::lock_guard<std::mutex> lock(mutex);
    GameSession& game =
            create_game_locked(next_game_id++, game_name, map_id, generate_join_code(), false);
    return enter_locked(&game, CREATE_GAME, player_name, skin, outgoing);
}

EnterResult GamesManager::join_and_enter(const std::string& join_code,
                                         const std::string& player_name,
                                         const std::vector<SkinLayerDTO>& skin,
                                         Queue<ServerResponseDTO>& outgoing) {
    EnterResult result{.error = INVALID_JOIN_CODE};
    uint16_t game_id = 0;
    {
        std::lock_guard<std::mutex> lock(mutex);
        GameSession* game = find_by_join_code_locked(join_code);
        if (game == nullptr)
            return result;
        game_id = game->get_id();
        if (game->is_multiplayer())
            result = enter_locked(game, JOIN_GAME, player_name, skin, outgoing);
    }
    if (result.session == nullptr)
        release_if_empty(game_id);
    return result;
}

EnterResult GamesManager::load_and_enter(uint16_t game_id, const std::string& player_name,
                                         Queue<ServerResponseDTO>& outgoing) {
    EnterResult result{.error = GAME_NOT_EXISTS};
    {
        std::lock_guard<std::mutex> lock(mutex);
        GameSession* game = find_by_id_locked(game_id);
        if (game == nullptr)
            return result;
        result = enter_locked(game, LOAD_GAME, player_name, {}, outgoing);
    }
    if (result.session == nullptr)
        release_if_empty(game_id);
    return result;
}

void GamesManager::release_if_empty(uint16_t game_id) {
    std::unique_ptr<GameSession> finished;
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto it = games.find(game_id);
        if (it == games.end() || it->second->has_connected_players())
            return;
        finished = std::move(it->second);
        games.erase(it);
        closing.emplace(game_id, finished->get_join_code());
    }

    StoredGame stored{finished->get_header(), finished->get_map_id(), finished->get_member_skins()};
    finished.reset();

    std::lock_guard<std::mutex> lock(mutex);
    closing.erase(game_id);
    if (std::filesystem::exists(GameSaver::path_for(stored.header.join_code)))
        stored_games.emplace(game_id, std::move(stored));
}


void GamesManager::stop_all() {
    std::lock_guard<std::mutex> lock(mutex);
    games.clear();
    stored_games.clear();
}

GamesManager::~GamesManager() { stop_all(); }
