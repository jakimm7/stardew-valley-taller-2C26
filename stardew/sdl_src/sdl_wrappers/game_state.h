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
    std::string chat_message;
    std::optional<std::string>
            chat_draft;  // lo que se esta escribiendo; nullopt si el chat esta cerrado
    bool waiting_for_day = false;
    size_t selected_inventory_slot = 0;
    std::optional<uint16_t> active_merchant;  // ultimo comerciante que te saludo
    std::unordered_map<int, std::vector<InventorySlotDTO>> players_inventories;
    std::optional<MerchantDialog> merchant_dialog;
    std::mutex m;

    std::string direction_to_state(uint8_t direction);

public:
    void update_entity(int id, int x, int y, uint8_t direction);

    void update_entity_energy(int id, uint8_t energy);
    void update_entity_health(int id, uint8_t health);
    void update_entity_gold(int id, uint16_t gold);
    void update_time(uint16_t day, uint8_t hour, uint8_t minute);

    void set_waiting_for_day(bool waiting);
    bool is_waiting_for_day();
    GameTime get_time();
    void pass_out_entity(int id);

    void update_entity_stats(int id, uint16_t hp, uint16_t energy, uint16_t gold, bool unconscious);

    void add_chat_message(const std::string& message);
    std::string get_chat_message();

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
    void set_selected_inventory_slot(size_t slot);
    size_t get_selected_inventory_slot();

    // Comerciante al que van los comandos "/..." del chat
    void set_active_merchant(uint16_t merchant_id);
    std::optional<uint16_t> get_active_merchant();

    void update_entities(const std::vector<EntityDTO>& changed);
    void update_world(const std::vector<EntityDTO>& world);
};

#endif
