#include <atomic>
#include <string>

#include <SDL2/SDL.h>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/world_map.h"

#include "../audio/sound_manager.h"
#include "game_state.h"

class InputHandler {
private:
    int my_id;
    Queue<OperationDTO>& outgoing_queue;
    std::atomic<bool>& is_running;
    GameState& game_state;
    const WorldMap& world_map;
    SoundManager& sound_manager;
    bool& menu_open;
    bool& sound_settings_open;
    bool& chest_open;
    bool& return_to_lobby;
    bool writing_chat = false;
    std::string chat_text;

    void handle_keydown(const SDL_Event& event);

    void handle_clicking_npc(const SDL_Event& event);

    void click_option_menu(int option);
    void handle_clicking_menu(const SDL_Event& event);

    void handle_clicking_chest(int world_x, int world_y, const EntityRender& entity,
                               const EntityRender& player);
    void click_inventory_from_chest(const SDL_Event& event, int inventory_x);
    void click_chest_slot(const SDL_Event& event);
    void handle_clicking_inventory_chest(const SDL_Event& event);

    void handle_mouse_click(const SDL_Event& event);

    void handle_chat_typing(const SDL_Event& event);
    void send_chat_message();
    void open_chat(const std::string& initial_text);
    void close_chat();

    void pick_up_nearest_loot();

public:
    InputHandler(int id, Queue<OperationDTO>& queue, std::atomic<bool>& running_flag,
                 GameState& game_state, const WorldMap& world_map, SoundManager& sound_manager,
                 bool& menu_open, bool& sound_settings_open, bool& chest_open,
                 bool& return_to_lobby);

    void poll_events();
};
