#ifndef GAME_WORLD_H
#define GAME_WORLD_H

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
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
#include "model/decorations.h"
#include "model/house.h"
#include "model/loot.h"
#include "model/market_modifiers.h"
#include "model/npc.h"

#include "community_center.h"
#include "farm.h"
#include "game_clock.h"
#include "gift_exchange.h"
#include "mine.h"
#include "player.h"
#include "zone_layout.h"

class GameWorld {
private:
    bool in_reach(const Player& player, const LootDrop& drop) const;
    bool is_gold_chest(const LootDrop& drop) const;
    bool give_loot(Player& player, LootDrop& drop);
    const GameConfig& config;
    const WorldMap& map;
    const ZoneLayout& zones;
    std::mt19937 rng;  // generador random para el oro
    std::map<uint16_t, Player> players;
    std::map<std::string, PlayerSave> offline_players;
    House house;
    MarketModifiers market;
    Decorations decorations;                       // muebles colocados en la casa y la granja
    std::map<std::string, BedPosition> bed_spots;  // donde dejo su cama cada jugador
    std::vector<std::unique_ptr<NPC>> npcs;
    Mine mine;
    std::vector<LootDrop> loot;  // items tirados en el piso, de todas las zonas
    uint16_t next_loot_id = 0;
    GameClock clock;
    bool minute_is_10_multiple;
    bool new_day_started;
    std::vector<std::string> fainted_at_night;
    Farm farm;
    CommunityCenter community_center;
    bool bundle_completed_pending = false;
    bool center_completed_pending = false;
    AnimalFarm animals;                  // vacas y gallinas de la granja
    uint16_t cows_ready_today = 0;       // para avisar por el chat al empezar el dia
    uint16_t crops_withered_today = 0;   // idem: cultivos que se resecaron anoche
    uint16_t crops_thirsty_today = 0;    // idem: cultivos que hay que regar hoy
    uint16_t crops_thirsty_now = 0;      // cultivos que volvieron a pedir agua en el dia
    bool thirst_notice_pending = false;  // empezo una ventana de riego: hay que avisar
    bool farm_refresh_pending = false;   // hay que reenviar la granja (cambio quien pide agua)
    std::map<uint16_t, uint8_t> sent_hints;
    GiftExchange gifts;  // regalos entre jugadores pendientes de respuesta
    std::vector<ServerResponseDTO> combat_notices;
    std::vector<GiftDelivery> gift_notices;  // avisos de regalos que vencieron o se cancelaron
    bool zone_changed;
    bool loot_changed;
    void refresh_mine_levels();
    bool feet_blocked(const Player& player) const;

    void use_tool(Player& player, uint16_t tool_type, ServerResponseDTO& response);
    void place_furniture(Player& player, uint16_t slot, int tile_x, int tile_y,
                         ServerResponseDTO& response);
    // Motivo por el que no se puede poner algo de w x h baldosas en (tile_x, tile_y) de la
    // zona, o nullopt si se puede. Los ignore son el mueble o la cama que se esta moviendo.
    std::optional<std::string> check_furniture_spot(uint8_t zone, int tile_x, int tile_y, int w,
                                                    int h,
                                                    std::optional<uint16_t> ignore_decoration,
                                                    std::optional<uint16_t> ignore_bed) const;
    bool decoration_at_tile(uint8_t zone, int tile_x, int tile_y) const;
    void pick_up_decoration(Player& player, uint16_t id, ServerResponseDTO& response);
    void move_decoration(Player& player, uint16_t id, uint16_t x, uint16_t y,
                         ServerResponseDTO& response);
    void move_bed(uint16_t player_id, uint16_t x, uint16_t y, ServerResponseDTO& response);
    // Si hay una vaca lista en la baldosa de adelante, la ordena y devuelve true.
    bool try_milk(Player& player, ServerResponseDTO& response);
    std::pair<int, int> facing_center(const Player& player) const;
    bool can_talk_to(const Player& player, const NPC& npc) const;

    bool can_sleep(const Player& player) const;
    bool can_talk(const Player& player) const;
    bool can_open_gold_chest(const Player& player) const;
    bool can_open_chest(const Player& player) const;
    bool can_milk(const Player& player) const;
    bool warp_in_reach(const Player& player, const Warp& warp) const;
    bool can_use_warp(const Player& player) const;
    bool can_gift(const Player& player) const;
    bool is_in_community_center(const Player& player) const;
    // set_number arranca en 1, en el orden de CommunityCenter::to_dto
    bool cheat_complete_bundle(uint8_t set_number);
    bool cheat_complete_all_bundles();
    // False si no esta en la mina o ya esta en el ultimo nivel.
    bool cheat_next_mine_level(uint16_t player_id);
    void change_zone_to_tile(uint16_t player_id, uint8_t zone, int tile_x, int tile_y);
    void deliver_bundle_rewards(const RewardContext& context);

public:
    GameWorld(const GameConfig& cfg, const WorldMap& map, const ZoneLayout& zones);

    void add_player(uint16_t player_id, const std::string& name, std::vector<SkinLayerDTO> skin);
    void remove_player(uint16_t player_id);
    bool has_player(uint16_t player_id) const;
    uint8_t get_player_zone(uint16_t player_id) const;
    uint8_t get_player_direction(uint16_t player_id) const;
    std::vector<uint16_t> players_in_zone(uint8_t zone) const;

    ServerResponseDTO move_player(uint16_t player_id, uint8_t direction);
    // Devuelve false si el cheat todavia no esta implementado.
    bool apply_cheat(uint16_t player_id, const OperationDTO& dto);
    void change_zone(uint16_t player_id, uint8_t new_zone, uint16_t x, uint16_t y);
    ServerResponseDTO use_warp(uint16_t player_id, uint16_t warp_id);
    ServerResponseDTO player_sleep(uint16_t player_id);
    // Cada comerciante sortea lo que ofrece hoy.
    void restock_merchants();
    // Saca los cofres de oro que quedaron en la cueva y pone chests.per_day nuevos al azar.
    void restock_chests();
    ServerResponseDTO talk_to_npc(uint16_t player_id, uint16_t npc_id) const;
    uint8_t interaction_hint(uint16_t player_id) const;
    std::vector<ServerResponseDTO> take_hint_updates();
    ServerResponseDTO send_npc_command(uint16_t player_id, const OperationDTO& dto);

    ServerResponseDTO build_zone_snapshot(uint16_t player_id) const;
    ServerResponseDTO build_player_chat(uint16_t sender_id, const OperationDTO& dto) const;
    ServerResponseDTO build_enemy_update(uint8_t zone);
    ServerResponseDTO build_players_location() const;
    std::set<uint8_t> take_hazard_zones_changed();

    // Tira un item al piso (por ejemplo, cuando muere un mob).
    void drop_item(uint8_t zone, uint16_t x, uint16_t y, const Item& item);
    // SERVER_IMPULSE/LOOT_UPDATE con todo el loot de la zona.
    ServerResponseDTO build_loot_update(uint8_t zone) const;
    // El jugador agarra un drop: responde INTERACT/LOOT con el inventario actualizado.
    // Levanta un item del piso. Si es un cofre de oro de la cueva, lo abre: da oro y
    // response.message dice cuanto (el GameLoop se lo avisa al jugador por el chat).
    ServerResponseDTO pick_up_loot(uint16_t player_id, uint16_t loot_id);
    std::set<uint16_t> collect_nearby_loot();
    // ENTITY_UPDATE con un jugador, para los demas de su zona (sin skin).
    ServerResponseDTO build_player_update(uint16_t player_id) const;
    ServerResponseDTO build_time_change() const;
    std::vector<ServerResponseDTO> build_stats_updates() const;
    ServerResponseDTO build_stats_update(uint16_t player_id) const;
    ServerResponseDTO build_inventory_update(uint16_t player_id) const;
    bool has_zone_changed() const;
    bool has_loot_changed() const;
    const std::unordered_set<uint16_t>& get_hurt_players() const;
    ServerResponseDTO build_rest_notice(uint16_t player_id) const;
    ServerResponseDTO build_presence_notice(uint16_t player_id, bool joined) const;
    ServerResponseDTO build_chest_notice(const std::string& message) const;
    std::vector<ServerResponseDTO> build_night_faint_notices() const;
    // Avisos de la granja al empezar el dia: vacas listas y cultivos resecos.
    std::vector<ServerResponseDTO> build_farm_notices() const;
    // INTERACT/PLAYER: ofrecer, aceptar o rechazar un regalo. Devuelve a quien mandarle que.
    std::vector<GiftDelivery> gift_action(uint16_t player_id, const OperationDTO& dto);
    // Avisos de regalos que vencieron o se cancelaron (porque alguien se fue), una sola vez.
    std::vector<GiftDelivery> take_gift_notices();
    std::vector<ServerResponseDTO> take_combat_notices();
    // Aviso (una sola vez) de que hay cultivos que volvieron a pedir agua en el dia.
    std::vector<ServerResponseDTO> take_thirst_notices();
    // true (una vez) si empezo una ventana de riego: hay que reenviar el snapshot de la granja.
    bool take_farm_refresh();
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
    // INVENTORY/FURNITURE: coloca el mueble del slot en la baldosa de (x, y) px de su zona.
    ServerResponseDTO place_furniture_at(uint16_t player_id, uint16_t slot, uint16_t x, uint16_t y);
    // INTERACT/DECORATION: retirar o mover un mueble, o mover la cama propia.
    ServerResponseDTO decoration_action(uint16_t player_id, const OperationDTO& dto);
    // INTERACT/CHEST: ver, guardar o sacar items de un cofre que el jugador tiene cerca.
    ServerResponseDTO chest_action(uint16_t player_id, const OperationDTO& dto);
    ServerResponseDTO community_center_action(uint16_t player_id, const OperationDTO& dto);
    bool take_bundle_completed();
    bool take_center_completed();
    bool is_center_complete() const;
    ServerResponseDTO build_center_completed(bool multiplayer) const;
    void set_player_movement(uint16_t id, uint8_t action);
    std::vector<uint16_t> get_moving_players() const;
};

#endif
