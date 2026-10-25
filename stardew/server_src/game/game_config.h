#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <toml++/toml.hpp>

#define DEFAULT_TPS 30
#define DEFAULT_INITIAL_HP 100
#define DEFAULT_INITIAL_ENERGY 100
#define DEFAULT_MIN_GOLD 0
#define DEFAULT_MAX_GOLD 100
#define DEFAULT_SPAWN_X 10
#define DEFAULT_SPAWN_Y 10
#define DEFAULT_ZONE_SPAWN_X 5
#define DEFAULT_ZONE_SPAWN_Y 5
#define DEFAULT_PLAYER_STEP 1
#define DEFAULT_MAX_PLAYERS 4

struct GameConfig {
    int ticks_per_second;
    uint16_t initial_hp;
    uint16_t initial_energy;
    uint16_t min_initial_gold;
    uint16_t max_initial_gold;
    uint16_t spawn_x;
    uint16_t spawn_y;
    uint16_t zone_spawn_x;
    uint16_t zone_spawn_y;
    uint16_t player_step;
    uint8_t max_players;
    std::vector<std::string> maps;

    static GameConfig load_from_file(const std::string& path) {
        toml::table config_data = toml::parse_file(path);

        GameConfig cfg{};
        cfg.ticks_per_second = config_data["server"]["ticks_per_second"].value_or(DEFAULT_TPS);
        cfg.initial_hp = config_data["player"]["initial_hp"].value_or(DEFAULT_INITIAL_HP);
        cfg.initial_energy = config_data["player"]["initial_energy"].value_or(DEFAULT_INITIAL_ENERGY);
        cfg.min_initial_gold = config_data["player"]["min_initial_gold"].value_or(DEFAULT_MIN_GOLD);
        cfg.max_initial_gold = config_data["player"]["max_initial_gold"].value_or(DEFAULT_MAX_GOLD);
        cfg.spawn_x = config_data["player"]["spawn_x"].value_or(DEFAULT_SPAWN_X);
        cfg.spawn_y = config_data["player"]["spawn_y"].value_or(DEFAULT_SPAWN_Y);
        cfg.zone_spawn_x = config_data["player"]["zone_spawn_x"].value_or(DEFAULT_ZONE_SPAWN_X);
        cfg.zone_spawn_y = config_data["player"]["zone_spawn_y"].value_or(DEFAULT_ZONE_SPAWN_Y);
        cfg.player_step = config_data["player"]["player_step"].value_or(DEFAULT_PLAYER_STEP);
        cfg.max_players = config_data["server"]["max_players"].value_or(DEFAULT_MAX_PLAYERS);

        if (const toml::array* map_names = config_data["server"]["maps"].as_array()) {
            for (const auto& map_name : *map_names) {
                if (auto name = map_name.value<std::string>())
                    cfg.maps.push_back(*name);
            }
        }

        if (cfg.ticks_per_second <= 0)
            throw std::runtime_error("config: server.ticks_per_second debe ser mayor a 0");
        if (cfg.max_players == 0)
            throw std::runtime_error("config: server.max_players debe ser mayor a 0");
        if (cfg.min_initial_gold > cfg.max_initial_gold)
            throw std::runtime_error("config: player.min_initial_gold no puede superar a max_initial_gold");
        if (cfg.maps.empty())
            throw std::runtime_error("config: server.maps debe tener al menos un mapa");

        return cfg;
    }
};

#endif