#ifndef OUTPUT_HANDLER_H_
#define OUTPUT_HANDLER_H_

#include <atomic>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../sdl_wrappers/game_state.h"

class OutputHandler {
private:
    int my_id;
    SDL2pp::Window& window;
    std::atomic<bool>& running;
    Queue<ServerResponseDTO>& incoming;
    GameState& game_state;
    std::unordered_map<uint8_t, std::function<void(const ServerResponseDTO&)>> domain_handlers;

    void set_title(const ServerResponseDTO& response) const;

    void set_movement_handler();

    void set_map_handler();

    void set_settings_handler();

    void set_interact_chest_handler(const ServerResponseDTO& response);
    void merchant_dialogue(const ServerResponseDTO& response);
    void set_interact_merchant_handler(const ServerResponseDTO& response);
    void set_interact_inventory_handler(const ServerResponseDTO& response);
    void set_interact_bed_handler(const ServerResponseDTO& response);
    void set_interact_decoration_handler(const ServerResponseDTO& response);
    void set_interact_player_handler(const ServerResponseDTO& response);
    void set_interact_community_center_handler(const ServerResponseDTO& response);
    void set_interact_loot_handler(const ServerResponseDTO& response);
    void set_interact_handler();

    void set_server_impulse_stats_update_handler(const ServerResponseDTO& response);
    void set_server_impulse_gift_handler(const ServerResponseDTO& response);
    void set_server_impulse_handler();

    void set_chat_handler();

public:
    OutputHandler(int id_jugador, SDL2pp::Window& window, std::atomic<bool>& running,
                  Queue<ServerResponseDTO>& incoming, GameState& game_state);

    void process_messages();
};

#endif
