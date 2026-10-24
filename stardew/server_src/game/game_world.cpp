#include "game_world.h"

#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;

#define STATUS_OK 1 // tendría q ir en common

GameWorld::GameWorld(const GameConfig& cfg)
    : config(cfg), rng(std::random_device{}()),
    current_ticks(0), is_multiplayer(false) {}

void GameWorld::add_player(uint16_t player_id, const std::string& name) {
    std::uniform_int_distribution<uint16_t> gold_dist(
        config.min_initial_gold,
        config.max_initial_gold
    );
    uint16_t initial_gold = gold_dist(rng);

    players.emplace(
        player_id,
        Player(
            player_id,
            name,
            FARM,
            config.spawn_x,
            config.spawn_y,
            config.initial_hp,
            config.initial_energy,
            initial_gold
        )
    );
}

ServerResponseDTO GameWorld::move_player(uint16_t player_id, uint8_t direction) {
    Player& player = players.at(player_id);
    player.move(direction, config.player_step);
    return player.build_movement_dto();
}

ServerResponseDTO GameWorld::change_zone(uint16_t player_id, uint8_t new_zone) {
    Player& player = players.at(player_id);
    player.change_zone(new_zone, config.zone_spawn_x, config.zone_spawn_y);
    return build_zone_snapshot(player, new_zone);
}