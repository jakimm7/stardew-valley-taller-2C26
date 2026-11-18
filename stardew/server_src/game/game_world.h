#ifndef GAME_WORLD_H
#define GAME_WORLD_H

#include <cstdint>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/world_map.h"
#include "../config/game_config.h"
#include "model/animal_farm.h"
#include "model/enemy.h"
#include "model/farm_land.h"
#include "model/house.h"
#include "model/loot.h"
#include "model/npc.h"
#include "model/storage_chest.h"

#include "game_clock.h"
#include "level_spawner.h"
#include "player.h"
#include "zone_layout.h"

class GameWorld {
private:
    const GameConfig& config;
    const WorldMap& map;
    const ZoneLayout& zones;
    std::mt19937 rng;  // generador random para el oro
    std::map<uint16_t, Player> players;
    std::map<std::string, PlayerSave> offline_players;
    House house;
    std::vector<std::unique_ptr<NPC>> npcs;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<std::unique_ptr<Enemy>> fallen;
    LevelSpawner spawner;
    uint16_t next_enemy_id = 0;
    std::set<uint8_t> populated_levels;
    std::vector<LootDrop> loot;  // items tirados en el piso, de todas las zonas
    uint16_t next_loot_id = 0;
    std::vector<StorageChest> chests;  // cofres para guardar items, colocados en la granja
    uint16_t next_chest_id = 0;
    GameClock clock;
    bool minute_is_10_multiple;
    bool new_day_started;
    std::vector<std::string> fainted_at_night;
    std::unordered_set<uint16_t> hurt_players;
    FarmLand farm_land;
    AnimalFarm animals;                 // vacas y gallinas de la granja
    uint16_t cows_ready_today = 0;      // para avisar por el chat al empezar el dia
    uint16_t crops_withered_today = 0;  // idem: cultivos que se resecaron anoche
    uint16_t crops_thirsty_today = 0;   // idem: cultivos que hay que regar hoy
    bool zone_changed;
    bool loot_changed;
    void enemies_attack(int ticks);
    void refresh_mine_levels();
    void take_warp(uint16_t player_id);

    void reward_kill(Player& killer, const Enemy& enemy);
    void remove_dead_enemies();
    void revive_fallen(int ticks);
    bool has_hurt_player_near(const Enemy& enemy) const;
    const Player* chase_target(const Enemy& enemy) const;
    void use_tool(Player& player, uint16_t tool_type, ServerResponseDTO& response);
    void attack_enemy(Player& player, ServerResponseDTO& response);
    void till_soil(Player& player, ServerResponseDTO& response);
    void plant_seed(Player& player, uint16_t slot, uint16_t seed_type, ServerResponseDTO& response);
    void water_crop(Player& player, ServerResponseDTO& response);
    bool try_harvest(Player& player, ServerResponseDTO& response);
    // Si hay una vaca lista en la baldosa de adelante, la ordena y devuelve true.
    bool try_milk(Player& player, ServerResponseDTO& response);
    std::optional<std::pair<uint16_t, uint16_t>> farm_tile_in_front(
            const Player& player, ServerResponseDTO& response) const;
    // Coloca el cofre del slot en la baldosa de adelante (solo en la granja).
    void place_chest(Player& player, uint16_t slot, ServerResponseDTO& response);
    StorageChest* chest_at_tile(uint16_t tile_x, uint16_t tile_y);

public:
    GameWorld(const GameConfig& cfg, const WorldMap& map, const ZoneLayout& zones);

    void add_player(uint16_t player_id, const std::string& name, std::vector<SkinLayerDTO> skin);
    void remove_player(uint16_t player_id);
    bool has_player(uint16_t player_id) const;
    uint8_t get_player_zone(uint16_t player_id) const;
    std::vector<uint16_t> players_in_zone(uint8_t zone) const;

    ServerResponseDTO move_player(uint16_t player_id, uint8_t direction);
    ServerResponseDTO decrease_player_hp(uint16_t player_id, uint16_t damage);
    ServerResponseDTO decrease_player_energy(uint16_t player_id, uint16_t reason);
    ServerResponseDTO increase_player_gold(uint16_t player_id, uint16_t amount);
    void change_zone(uint16_t player_id, uint8_t new_zone);
    void change_zone(uint16_t player_id, uint8_t new_zone, uint16_t x, uint16_t y);
    ServerResponseDTO player_sleep(uint16_t player_id);
    // Cada comerciante sortea lo que ofrece hoy.
    void restock_merchants();
    // Saca los cofres de oro que quedaron en la cueva y pone chests.per_day nuevos al azar.
    void restock_chests();
    ServerResponseDTO talk_to_npc(uint16_t player_id, uint16_t npc_id) const;
    ServerResponseDTO send_npc_command(uint16_t player_id, const OperationDTO& dto);

    ServerResponseDTO build_zone_snapshot(uint16_t player_id) const;
    ServerResponseDTO build_player_chat(uint16_t sender_id, const OperationDTO& dto) const;
    ServerResponseDTO build_enemy_update(uint8_t zone);

    // Tira un item al piso (por ejemplo, cuando muere un mob).
    void drop_item(uint8_t zone, uint16_t x, uint16_t y, const Item& item);
    // SERVER_IMPULSE/LOOT_UPDATE con todo el loot de la zona.
    ServerResponseDTO build_loot_update(uint8_t zone) const;
    // El jugador agarra un drop: responde INTERACT/LOOT con el inventario actualizado.
    // Levanta un item del piso. Si es un cofre de oro de la cueva, lo abre: da oro y
    // response.message dice cuanto (el GameLoop se lo avisa al jugador por el chat).
    ServerResponseDTO pick_up_loot(uint16_t player_id, uint16_t loot_id);
    // ENTITY_UPDATE con un jugador, para los demas de su zona (sin skin).
    ServerResponseDTO build_player_update(uint16_t player_id) const;
    ServerResponseDTO build_time_change() const;
    std::vector<ServerResponseDTO> build_stats_updates() const;
    ServerResponseDTO build_stats_update(uint16_t player_id) const;
    bool has_zone_changed() const;
    bool has_loot_changed() const;
    const std::unordered_set<uint16_t>& get_hurt_players() const;
    ServerResponseDTO build_rest_notice(uint16_t player_id) const;
    std::vector<ServerResponseDTO> build_night_faint_notices() const;
    // Avisos de la granja al empezar el dia: vacas listas y cultivos resecos.
    std::vector<ServerResponseDTO> build_farm_notices() const;
    // ENTITY_UPDATE con los animales que se movieron o cambiaron (vacio si ninguno).
    ServerResponseDTO build_animal_update();
    // true (una vez) si se compraron o vendieron animales: hay que mandar el snapshot de la granja.
    bool take_animals_changed();
    uint8_t get_farm_zone() const;

    void update(int ticks_to_advance);
    bool is_minute_10_multiple() const;

    bool is_player_unconscious(uint16_t player_id) const;
    bool all_players_ready() const;
    void restore_players_stats();
    void wake_up_players();
    bool is_new_day() const;
    bool is_player_sleeping(uint16_t player_id) const;

    std::string get_player_name(uint16_t player_id) const;
    std::unordered_map<std::string, uint16_t> get_active_players() const;

    WorldSave build_save() const;
    void load_save(const WorldSave& save);

    ServerResponseDTO use_item(uint16_t player_id, uint16_t slot_id);
    // INTERACT/CHEST: ver, guardar o sacar items de un cofre que el jugador tiene cerca.
    ServerResponseDTO chest_action(uint16_t player_id, const OperationDTO& dto);
};

#endif
