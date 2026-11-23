#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol_constants.h"
#include "../../sdl_src/sdl_constants.h"
#include "../sdl_structs.h"

class GameState {
private:
    mutable std::mutex m;
    std::unordered_map<int, EntityRender> entities;

    GameTime time;
    uint8_t current_zone = 0;
    bool waiting_for_day = false;
    bool center_completed = false;
    uint8_t interaction_hint = Protocol_constants::HINT_NONE;

    std::vector<ChatMessage> chat_messages;
    std::optional<std::string> chat_draft;
    std::optional<MerchantDialog> merchant_dialog;

    size_t selected_inventory_slot = 0;
    std::optional<int> selected_furniture;  // clave en `entities` del mueble o cama a mover
    std::chrono::steady_clock::time_point tool_swing_start{};

    std::unordered_map<int, std::vector<InventorySlotDTO>> players_inventories;
    std::vector<LootDTO> loot;

    std::vector<PlayerLocationDTO> player_locations;
    bool world_map_open = false;

    bool chest_open = false;
    uint16_t open_chest_id = 0;
    std::vector<BundleDTO> bundles;
    bool bundles_panel_open = false;
    bool endgame_open = false;
    bool endgame_multiplayer = false;
    uint16_t endgame_day = 0;
    std::vector<std::string> endgame_participants;
    std::vector<BundleDTO> endgame_bundles;
    int endgame_scroll = 0;
    int endgame_scroll_max = 0;
    std::vector<InventorySlotDTO> chest_inventory;

    std::string multiplayer_code;

    std::string direction_to_state(uint8_t direction);

    std::optional<GiftOffer> gift_offer;

    // Flags para los sonidos de daño
    SoundChart sound_chart;

public:
    // Metodos para el sound player
    bool did_player_take_damage();
    bool did_enemy_take_damage();
    bool did_player_exchange_money();
    bool did_player_click();
    bool did_player_pickup_item();
    bool did_player_milk();
    bool did_player_cut();
    bool did_player_discover_mineral();
    bool is_menu_open();
    bool is_menu_active();
    bool did_player_water();
    bool is_chest_active();

    void set_water_flag();
    void set_center_completed();
    bool is_center_completed();
    void open_endgame(const ServerResponseDTO& response);
    void close_endgame();
    bool is_endgame_open();
    ServerResponseDTO get_endgame();
    int get_endgame_scroll();
    void scroll_endgame(int delta);
    void set_endgame_scroll_max(int maximum);
    void set_interaction_hint(uint8_t hint);
    uint8_t get_interaction_hint();
    void set_menu_open_flag();
    void set_click_flag();
    void set_pickup_item_flag();
    void set_milk_flag();
    void set_cut_flag();
    void set_discover_mineral_flag();

    void close_menu();
    void clear_player_damage_flag();
    void clear_enemy_damage_flag();
    void clear_money_exchange_flag();
    void clear_menu_open_flag();
    void clear_water_flag();
    void clear_click_flag();
    void clear_pickup_item_flag();
    void clear_milk_flag();
    void clear_cut_flag();
    void clear_discover_mineral_flag();

    void update_entity_position(int id, int x, int y, uint8_t direction);

    void update_entity_energy(int id, uint8_t energy);
    void update_entity_health(int id, uint8_t health);
    void update_entity_gold(int id, uint16_t gold);
    void update_time(uint16_t day, uint8_t hour, uint8_t minute);

    void set_waiting_for_day(bool waiting);
    bool is_waiting_for_day();
    bool is_unconscious(int id);
    GameTime get_time();

    void set_current_zone(uint8_t zone);
    uint8_t get_current_zone();

    void pass_out_entity(int id);

    void update_entity_stats(int id, uint16_t hp, uint16_t energy, uint16_t gold, bool unconscious);

    void add_chat_message(const std::string& message);
    void add_chat_message(const std::string& sender, const std::string& message, bool is_private,
                          bool is_own = false);
    std::vector<ChatMessage> get_chat_messages();

    // Texto que el jugador esta escribiendo, para dibujarlo mientras tipea
    void set_chat_draft(std::optional<std::string> draft);
    std::optional<std::string> get_chat_draft();

    void open_merchant(uint16_t id, const std::string& name, const std::string& greeting,
                       const std::vector<std::string>& commands);
    void close_merchant();
    std::optional<MerchantDialog> get_merchant_dialog();
    void set_merchant_catalog(uint16_t merchant_id, const std::string& catalog,
                              const std::vector<CatalogEntryDTO>& entries);
    void scroll_merchant_catalog(int delta);
    void set_merchant_catalog_scroll_max(uint16_t merchant_id, int maximum);
    void set_merchant_catalog_hitboxes(uint16_t merchant_id, std::vector<CatalogHitbox> hitboxes);

    std::unordered_map<int, EntityRender> get_copy();

    std::vector<InventorySlotDTO> get_player_inventory(int player_id);
    void update_inventory(int player_id, const std::vector<InventorySlotDTO>& new_inventory);

    void open_chest(uint16_t chest_id, const std::vector<InventorySlotDTO>& items);
    void close_chest();
    void set_bundles(const std::vector<BundleDTO>& new_bundles);
    std::vector<BundleDTO> get_bundles();
    void open_bundles_panel();
    void close_bundles_panel();
    bool is_bundles_panel_open();
    bool is_chest_open();
    uint16_t get_open_chest_id();
    std::vector<InventorySlotDTO> get_chest_inventory();

    void set_selected_inventory_slot(size_t slot);
    size_t get_selected_inventory_slot();
    void set_selected_furniture(std::optional<int> render_id);
    std::optional<int> get_selected_furniture() const;
    void start_tool_swing();
    std::chrono::steady_clock::time_point get_tool_swing_start() const;

    void update_entities(const std::vector<EntityDTO>& changed);
    void update_world(const std::vector<EntityDTO>& world);

    // Loot del piso: LOOT_UPDATE trae siempre el de toda la zona, asi que se reemplaza entero
    void set_loot(const std::vector<LootDTO>& zone_loot);
    std::vector<LootDTO> get_loot();

    void set_multiplayer_code(const std::string& code);
    std::string get_multiplayer_code();

    void open_gift_offer(const GiftOffer& offer);
    void close_gift_offer();
    void set_gift_offer_error(const std::string& message);
    std::optional<GiftOffer> get_gift_offer();

    void set_player_locations(const std::vector<PlayerLocationDTO>& locations);
    std::vector<PlayerLocationDTO> get_player_locations();
    void toggle_world_map();
    void close_world_map();
    bool is_world_map_open();
};

#endif
