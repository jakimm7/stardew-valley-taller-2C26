#include "input_handler.h"

#include <unordered_map>

#include <SDL2/SDL_image.h>  // Si no lo pongo no me corre las flags
#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

InputHandler::InputHandler(int id, Queue<OperationDTO>& queue, std::atomic<bool>& running_flag):
        my_id(id), outgoing_queue(queue), is_running(running_flag) {}

void InputHandler::poll_events() {
    static const std::unordered_map<SDL_Keycode, OperationDTO> key_bindings = {
            {SDLK_d, {.domain = MOVEMENT, .action = RIGHT}},
            {SDLK_RIGHT, {.domain = MOVEMENT, .action = RIGHT}},
            {SDLK_a, {.domain = MOVEMENT, .action = LEFT}},
            {SDLK_LEFT, {.domain = MOVEMENT, .action = LEFT}},
            {SDLK_w, {.domain = MOVEMENT, .action = UP}},
            {SDLK_UP, {.domain = MOVEMENT, .action = UP}},
            {SDLK_s, {.domain = MOVEMENT, .action = DOWN}},
            {SDLK_DOWN, {.domain = MOVEMENT, .action = DOWN}},
            {SDLK_m, {.domain = SETTINGS, .action = MULTIPLAYER}},
            {SDLK_j,
             {.domain = DECREASE_HP,
              .action = DECREASE_HP_ACT,
              .target_id = static_cast<uint16_t>(my_id)}}
            //, {SDLK_ENTER, {.domain = CHAT, .action = PLAYER_CHAT, .message =
            // game_state.get_chat_message()}}
    };

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            is_running = false;
        } else if (event.type == SDL_KEYDOWN) {
            auto it = key_bindings.find(event.key.keysym.sym);
            if (it != key_bindings.end()) {
                outgoing_queue.push(it->second);
            }
        }
    }
}
