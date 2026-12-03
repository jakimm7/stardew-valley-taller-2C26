#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include <atomic>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol_constants.h"
#include "../../common_src/queue.h"
#include "../../common_src/world_map.h"
#include "../audio/sound_manager.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/video_settings.h"

class InputHandler {
private:
    int my_id;
    Queue<OperationDTO>& outgoing;
    std::atomic<bool>& is_running;
    GameState& game_state;
    const WorldMap& world_map;
    SoundManager& sound_manager;
    VideoSettings& video_settings;
    bool& menu_open;
    bool& sound_settings_open;
    bool& chest_open;
    bool& return_to_lobby;
    bool writing_chat = false;
    std::string chat_text;
    std::vector<SDL_Keycode> held_movement_keys;
    uint8_t sent_movement = Protocol_constants::STOP;
    int mouse_x = 0;
    int mouse_y = 0;

    void handle_keydown(const SDL_Event& event);

    static std::optional<uint8_t> movement_direction(SDL_Keycode key);
    void press_movement_key(SDL_Keycode key);
    void release_movement_key(SDL_Keycode key);
    bool is_movement_blocked() const;
    bool is_unconscious() const;
    void sync_movement();

    std::optional<size_t> merchant_command_at(const MerchantDialog& merchant, int x, int y) const;
    std::optional<CatalogHitbox> catalog_entry_at(const MerchantDialog& merchant, int x,
                                                  int y) const;
    void handle_clicking_npc(const SDL_Event& event);
    int next_catalog_quantity(const std::string& command) const;

    void click_option_menu(int option);
    std::optional<int> menu_option_at(int x, int y) const;
    bool is_sound_back_at(int x, int y) const;
    std::optional<std::pair<int, int>> sound_button_at(int x, int y) const;
    bool is_menu_button_at(int x, int y) const;
    void adjust_sound_setting(int row, int change);
    void handle_clicking_menu(const SDL_Event& event);

    static bool is_chest_in_reach(const EntityRender& chest, const EntityRender& player,
                                  int world_x, int world_y);
    static bool is_over_character(const EntityRender& entity, int world_x, int world_y);
    bool is_entity_clickable(const EntityRender& entity, const EntityRender& player, int world_x,
                             int world_y) const;
    void handle_clicking_chest(int world_x, int world_y, const EntityRender& entity,
                               const EntityRender& player);
    std::optional<size_t> inventory_slot_from_chest_at(int x, int y) const;
    std::optional<size_t> chest_slot_at(int x, int y) const;
    void handle_clicking_inventory_chest(const SDL_Event& event);

    void handle_mouse_click(const SDL_Event& event);
    bool is_world_clickable_at(int x, int y) const;
    void handle_right_click(const SDL_Event& event);

    bool handle_world_map_key(const SDL_Event& event);

    // Punto del mundo (px) bajo el click, con la misma camara que dibuja CameraRenderer.
    std::pair<int, int> to_world(const EntityRender& player, int screen_x, int screen_y) const;
    // Clave en `entities` del mueble (o de la cama propia, si include_bed) bajo el punto.
    std::optional<int> furniture_at(const std::unordered_map<int, EntityRender>& entities,
                                    int world_x, int world_y, bool include_bed) const;
    void move_selected_furniture(const EntityRender& selected, int world_x, int world_y);
    void place_selected_furniture_item(int world_x, int world_y);

    void handle_chat_typing(const SDL_Event& event);
    void send_chat_message();
    void open_chat(const std::string& initial_text);
    void close_chat();

    void pick_up_nearest_loot();

public:
    InputHandler(int id, Queue<OperationDTO>& outgoing, std::atomic<bool>& running_flag,
                 GameState& game_state, const WorldMap& world_map, SoundManager& sound_manager,
                 VideoSettings& video_settings, bool& menu_open, bool& sound_settings_open,
                 bool& chest_open, bool& return_to_lobby);

    void poll_events();
    bool is_pointing_at_clickable() const;
};

#endif
