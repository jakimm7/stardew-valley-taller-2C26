#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../sdl_src/sdl_constants.h"

class GameState {
private:
    std::unordered_map<int, EntityRender> entities;
    GameTime time;
    uint8_t current_zone = 0;
    std::vector<ChatMessage> chat_messages;
    std::optional<std::string> chat_draft;
    bool waiting_for_day = false;
    size_t selected_inventory_slot = 0;
    std::unordered_map<int, std::vector<InventorySlotDTO>> players_inventories;
    std::optional<MerchantDialog> merchant_dialog;
    std::vector<LootDTO> loot;  // loot del piso de la zona actual
    bool chest_open = false;
    uint16_t open_chest_id = 0;
    std::vector<InventorySlotDTO> chest_inventory;
    std::string multiplayer_code;
    std::mutex m;

    std::string direction_to_state(uint8_t direction);

    // Flags para los sonidos de daño
    // DESPUES PINTARIA HACER UN DTO
    bool player_took_damage_flag = false;
    bool enemy_took_damage_flag = false;
    bool player_do_money_exchange = false;
    bool open_menu = false;
    bool menu_active = false;
    bool player_water_flag = false;
    bool chest_active = false;
    bool player_click = false;
    bool player_pickup_item = false;
    bool player_milk = false;

public:
    // Metodos para el sound player
    bool did_player_take_damage();
    bool did_enemy_take_damage();
    bool did_player_exchange_money();
    bool did_player_click();
    bool did_player_pickup_item();
    bool did_player_milk();
    bool is_menu_open();
    bool is_menu_active();
    bool did_player_water();
    bool is_chest_active();
    void set_water_flag();
    void set_menu_open_flag();
    void close_menu();
    void clear_player_damage_flag();
    void clear_enemy_damage_flag();
    void clear_money_exchange_flag();
    void clear_menu_open_flag();
    void clear_water_flag();
    void set_click_flag();
    void clear_click_flag();
    void set_pickup_item_flag();
    void clear_pickup_item_flag();
    void set_milk_flag();
    void clear_milk_flag();

    void update_entity_position(int id, int x, int y, uint8_t direction);

    void update_entity_energy(int id, uint8_t energy);
    void update_entity_health(int id, uint8_t health);
    void update_entity_gold(int id, uint16_t gold);
    void update_time(uint16_t day, uint8_t hour, uint8_t minute);

    void set_waiting_for_day(bool waiting);
    bool is_waiting_for_day();
    GameTime get_time();

    void set_current_zone(uint8_t zone);
    uint8_t get_current_zone();

    void pass_out_entity(int id);

    void update_entity_stats(int id, uint16_t hp, uint16_t energy, uint16_t gold, bool unconscious);

    void add_chat_message(const std::string& message);
    std::vector<std::string> get_chat_messages();

    // Texto que el jugador esta escribiendo, para dibujarlo mientras tipea
    void set_chat_draft(std::optional<std::string> draft);
    std::optional<std::string> get_chat_draft();

    void open_merchant(uint16_t id, const std::string& name, const std::string& greeting,
                       const std::vector<std::string>& commands);
    void close_merchant();
    std::optional<MerchantDialog> get_merchant_dialog();

    std::unordered_map<int, EntityRender> get_copy();

    std::vector<InventorySlotDTO> get_player_inventory(int player_id);
    void update_inventory(int player_id, const std::vector<InventorySlotDTO>& new_inventory);

    void open_chest(uint16_t chest_id, const std::vector<InventorySlotDTO>& items);
    void close_chest();
    bool is_chest_open();
    uint16_t get_open_chest_id();
    std::vector<InventorySlotDTO> get_chest_inventory();

    void set_selected_inventory_slot(size_t slot);
    size_t get_selected_inventory_slot();

    void update_entities(const std::vector<EntityDTO>& changed);
    void update_world(const std::vector<EntityDTO>& world);

    // Loot del piso: LOOT_UPDATE trae siempre el de toda la zona, asi que se reemplaza entero
    void set_loot(const std::vector<LootDTO>& zone_loot);
    std::vector<LootDTO> get_loot();

    void set_multiplayer_code(const std::string& code);
    std::string get_multiplayer_code();
};

#endif
