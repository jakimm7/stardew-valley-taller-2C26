#include "input_handler.h"

#include <optional>
#include <unordered_map>

#include <SDL2/SDL_image.h>  // Si no lo pongo no me corre las flags
#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

InputHandler::InputHandler(int id, Queue<OperationDTO>& queue, std::atomic<bool>& running_flag,
                           GameState& state):
        my_id(id), outgoing_queue(queue), is_running(running_flag), game_state(state) {
    // SDL arranca con el ingreso de texto activado: lo apagamos hasta que se abra el chat,
    // asi las teclas no generan SDL_TEXTINPUT que handle_keydown leeria como teclas.
    SDL_StopTextInput();
}

void InputHandler::close_chat() {
    chat_text.clear();
    writing_chat = false;
    game_state.set_chat_draft(std::nullopt);
    SDL_StopTextInput();
}

void InputHandler::send_chat_message() {
    if (chat_text.empty()) {
        close_chat();  // Enter con el chat vacio lo cierra
        return;
    }

    // "/comando": va al ultimo comerciante con el que hablaste, sin la barra
    if (chat_text.rfind("/", 0) == 0) {
        std::optional<uint16_t> merchant = game_state.get_active_merchant();
        if (merchant) {
            outgoing_queue.push(OperationDTO{.domain = CHAT,
                                             .action = MERCHANT_CHAT,
                                             .target_id = *merchant,
                                             .message = chat_text.substr(1)});
        } else {
            game_state.add_chat_message("Primero habla con un comerciante (tecla E)");
        }
        close_chat();
        return;
    }

    OperationDTO chat_operation{
            .domain = CHAT, .action = PLAYER_CHAT, .sub_action = PUBLIC_CHAT, .message = chat_text};
    size_t recipient_start = std::string::npos;
    size_t message_start = std::string::npos;
    if (chat_text.rfind("@", 0) == 0) {
        recipient_start = 1;
        message_start = chat_text.find(' ', recipient_start);
    }

    if (recipient_start != std::string::npos && message_start != std::string::npos &&
        message_start + 1 < chat_text.size()) {
        chat_operation.sub_action = PRIVATE_CHAT;
        chat_operation.player_name =
                chat_text.substr(recipient_start, message_start - recipient_start);
        chat_operation.message = chat_text.substr(message_start + 1);
    }
    outgoing_queue.push(chat_operation);
    close_chat();
}

void InputHandler::handle_chat_typing(const SDL_Event& event) {
    if (event.type == SDL_TEXTINPUT) {
        chat_text += event.text.text;
        game_state.set_chat_draft(chat_text);
        return;
    }

    if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_RETURN) {
            send_chat_message();
        } else if (event.key.keysym.sym == SDLK_ESCAPE) {
            close_chat();
        } else if (event.key.keysym.sym == SDLK_BACKSPACE && !chat_text.empty()) {
            chat_text.pop_back();
            game_state.set_chat_draft(chat_text);
        }
    }
}

void InputHandler::talk_to_nearest_merchant() {
    const auto entities = game_state.get_copy();
    auto me = entities.find(my_id);
    if (me == entities.end())
        return;

    const EntityRender* nearest = nullptr;
    long best_distance = 0;
    for (const auto& [render_id, entity]: entities) {
        if (entity.type != ENTITY_TYPE_NPC)
            continue;
        const long dx = entity.x - me->second.x;
        const long dy = entity.y - me->second.y;
        const long distance = dx * dx + dy * dy;  // al cuadrado: alcanza para comparar
        if (nearest == nullptr || distance < best_distance) {
            nearest = &entity;
            best_distance = distance;
        }
    }
    if (nearest == nullptr)
        return;  // no hay comerciantes en esta zona

    outgoing_queue.push(OperationDTO{.domain = INTERACT,
                                     .action = MERCHANT,
                                     .target_id = static_cast<uint16_t>(nearest->id)});
}

void InputHandler::handle_keydown(const SDL_Event& event) {
    static const std::unordered_map<SDL_Keycode, OperationDTO> key_bindings = {
            {SDLK_d, OperationDTO{.domain = MOVEMENT, .action = RIGHT}},
            {SDLK_RIGHT, OperationDTO{.domain = MOVEMENT, .action = RIGHT}},
            {SDLK_a, OperationDTO{.domain = MOVEMENT, .action = LEFT}},
            {SDLK_LEFT, OperationDTO{.domain = MOVEMENT, .action = LEFT}},
            {SDLK_w, OperationDTO{.domain = MOVEMENT, .action = UP}},
            {SDLK_UP, OperationDTO{.domain = MOVEMENT, .action = UP}},
            {SDLK_s, OperationDTO{.domain = MOVEMENT, .action = DOWN}},
            {SDLK_DOWN, OperationDTO{.domain = MOVEMENT, .action = DOWN}},
            {SDLK_F1, OperationDTO{.domain = MAP, .action = FARM}},
            {SDLK_F2, OperationDTO{.domain = MAP, .action = MARKET}},
            {SDLK_F3, OperationDTO{.domain = MAP, .action = HOME}},
            {SDLK_F4, OperationDTO{.domain = MAP, .action = CAVE}},
            {SDLK_q, OperationDTO{.domain = INTERACT, .action = BED}},
            {SDLK_m, OperationDTO{.domain = SETTINGS, .action = MULTIPLAYER}},
            {SDLK_j, OperationDTO{.domain = DECREASE_HP,
                                  .action = DECREASE_HP_ACT,
                                  .target_id = static_cast<uint16_t>(my_id)}},
            {SDLK_k, OperationDTO{.domain = DECREASE_ENERGY,
                                  .action = DECREASE_ENERGY_ACT,
                                  .target_id = static_cast<uint16_t>(my_id)}},
            {SDLK_l, OperationDTO{.domain = INCREASE_GOLD,
                                  .action = INCREASE_GOLD_ACT,
                                  .target_id = static_cast<uint16_t>(my_id)}},
    };

    if (writing_chat) {
        handle_chat_typing(event);
        return;
    }

    if (event.key.keysym.sym == SDLK_RETURN) {
        writing_chat = true;
        game_state.set_chat_draft("");
        SDL_StartTextInput();
        return;
    }

    // Logica para seleccionar un slot del inventario con las teclas 1-9
    if (event.key.keysym.sym >= SDLK_1 && event.key.keysym.sym <= SDLK_9) {
        game_state.set_selected_inventory_slot(static_cast<size_t>(event.key.keysym.sym - SDLK_1));
        return;
    }

    // Logica para hablar con el comerciante mas cercano con la tecla E
    if (event.key.keysym.sym == SDLK_e) {
        talk_to_nearest_merchant();
        return;
    }

    // Logica para usar el item seleccionado del inventario con la tecla espacio
    if (event.key.keysym.sym == SDLK_SPACE) {
        const auto inventory = game_state.get_player_inventory(my_id);
        const size_t selected_slot = game_state.get_selected_inventory_slot();
        if (selected_slot < inventory.size() && inventory[selected_slot].item_id != ITEM_NONE) {
            outgoing_queue.push(OperationDTO{.domain = INTERACT,
                                             .action = INVENTORY,
                                             .sub_action = OBJECT,
                                             .target_id = static_cast<uint16_t>(selected_slot)});
        }
        return;
    }

    auto it = key_bindings.find(event.key.keysym.sym);
    if (it == key_bindings.end())
        return;

    if (game_state.is_waiting_for_day() && it->second.domain == MOVEMENT)
        return;

    outgoing_queue.push(it->second);
}


void InputHandler::poll_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            is_running = false;
        } else if (event.type == SDL_KEYDOWN || event.type == SDL_TEXTINPUT) {
            handle_keydown(event);
        }
    }
}
