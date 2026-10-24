#ifndef GAME_WORLD_H
#define GAME_WORLD_H

#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <vector>
#include "../../common_src/dtos.h"
#include "game_config.h"
#include "player.h"

class GameWorld {
private:
    const GameConfig& config;
    std::mt19937 rng; // generador random para el oro
    std::map<uint16_t, Player> players;
    int current_ticks;
    bool is_multiplayer;
    std::string join_code;

    ServerResponseDTO build_zone_snapshot(const Player& player, uint8_t zone) const;

public:
    explicit GameWorld(const GameConfig& cfg);

    void add_player(uint16_t player_id, const std::string& name);
    void remove_player(uint16_t player_id);

    ServerResponseDTO move_player(uint16_t player_id, uint8_t direction);
    ServerResponseDTO change_zone(uint16_t player_id, uint8_t new_zone);
    ServerResponseDTO interact(uint16_t player_id, const OperationDTO& dto);
    ServerResponseDTO process_chat(uint16_t player_id, const OperationDTO& dto);
    ServerResponseDTO enable_multiplayer(uint16_t player_id);

    void update(int ticks_to_advance);
    bool has_world_updates() const;
    ServerResponseDTO build_snapshot() const;
};

#endif