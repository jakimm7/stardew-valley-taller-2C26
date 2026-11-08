#include <atomic>
#include <string>

#include <SDL2/SDL.h>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"

#include "game_state.h"

class InputHandler {
private:
    int my_id;
    Queue<OperationDTO>& outgoing_queue;
    std::atomic<bool>& is_running;
    GameState& game_state;
    bool writing_chat = false;
    std::string chat_text;

    void handle_keydown(const SDL_Event& event);
    void handle_clicking_npc(const SDL_Event& event);
    void handle_mouse_click(const SDL_Event& event);
    void handle_chat_typing(const SDL_Event& event);
    void send_chat_message();
    void close_chat();
    // Le habla al comerciante mas cercano (el servidor valida que este en rango).
    void talk_to_nearest_merchant();

public:
    InputHandler(int id, Queue<OperationDTO>& queue, std::atomic<bool>& running_flag,
                 GameState& game_state);
    void poll_events();
};
