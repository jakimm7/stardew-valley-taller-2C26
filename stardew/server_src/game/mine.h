#ifndef MINE_H
#define MINE_H

#include <cstdint>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/world_map.h"
#include "../config/game_config.h"
#include "model/enemy.h"
#include "model/flame.h"
#include "model/kill_info.h"
#include "model/loot.h"
#include "model/mineral.h"
#include "model/trap.h"

#include "level_spawner.h"
#include "player.h"
#include "rock_spawner.h"
#include "trap_spawner.h"
#include "zone_layout.h"

class Mine {
private:
    const GameConfig& config;
    const WorldMap& map;
    const ZoneLayout& zones;
    LevelSpawner spawner;
    RockSpawner rock_spawner;
    TrapSpawner trap_spawner;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<std::unique_ptr<Mineral>> rocks;
    uint16_t next_rock_id = 0;
    std::vector<std::unique_ptr<Trap>> traps;
    uint16_t next_trap_id = 0;
    std::vector<std::unique_ptr<Enemy>> fallen;
    uint16_t next_enemy_id = 0;
    std::set<uint8_t> populated_levels;
    std::vector<Flame> flames;
    uint16_t next_flame_id = 0;
    std::set<uint8_t> hazard_zones_changed;
    std::unordered_set<uint16_t> hurt_players;
    std::unordered_set<uint16_t> hurt_in_room;
    std::map<uint16_t, int> skull_room_ticks;
    bool changed = false;

    std::vector<std::pair<int, int>> level_entrances(uint8_t zone) const;
    void enemies_attack(int ticks, std::map<uint16_t, Player>& players);
    void reward_kill(Player& killer, const Enemy& enemy, std::mt19937& rng,
                     std::vector<PendingDrop>& drops) const;
    void remove_dead_enemies();
    uint8_t depth_of(uint8_t zone) const;
    void revive_fallen(int ticks, const std::map<uint16_t, Player>& players);
    void count_skull_room_time(int ticks, const std::map<uint16_t, Player>& players);
    bool has_skull(uint8_t zone) const;
    bool has_hurt_player_near(const Enemy& enemy, const std::map<uint16_t, Player>& players) const;
    void shoot_flames(const std::map<uint16_t, Player>& players, std::mt19937& rng);
    void move_flames(int ticks, std::map<uint16_t, Player>& players);
    void update_traps(int ticks, std::map<uint16_t, Player>& players);
    bool hits_wall(const Flame& flame) const;
    const Player* closest_player(const Enemy& enemy, const std::map<uint16_t, Player>& players,
                                 float range) const;
    const Player* chase_target(const Enemy& enemy, const std::map<uint16_t, Player>& players) const;

public:
    Mine(const GameConfig& config, const WorldMap& map, const ZoneLayout& zones);

    // `loot`: lo tirado en el piso, para que las piedras nuevas no lo tapen.
    void refresh_levels(const std::map<uint16_t, Player>& players, std::mt19937& rng,
                        const std::vector<LootDrop>& loot);
    void update(int ticks, std::map<uint16_t, Player>& players, std::mt19937& rng);
    std::vector<PendingDrop> attack(Player& player, std::mt19937& rng, ServerResponseDTO& response,
                                    std::vector<KillInfo>& kills);
    std::vector<PendingDrop> mine_rock(Player& player, std::mt19937& rng,
                                       ServerResponseDTO& response);

    std::vector<EntityDTO> to_entity_dtos(uint8_t zone) const;
    ServerResponseDTO build_enemy_update(uint8_t zone);
    const std::unordered_set<uint16_t>& get_hurt_players() const;
    bool survived_room(const Player& player);
    bool has_rock_at(uint8_t zone, int tile_x, int tile_y) const;
    // Un enemigo puede pararse en esa baldosa: caminable y sin piedra.
    bool can_stand_at(uint8_t zone, int tile_x, int tile_y) const;

    bool has_changed() const;
    std::set<uint8_t> take_hazard_zones_changed();
    void reset_changed();
};

#endif
