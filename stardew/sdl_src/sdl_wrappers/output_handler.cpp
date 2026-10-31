#include "output_handler.h"

#include <iostream>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

OutputHandler::OutputHandler(int id_jugador, SDL2pp::Window& window, std::atomic<bool>& running,
                             Queue<ServerResponseDTO>& incoming, GameState& game_State):
        my_id(id_jugador),
        window(window),
        running(running),
        incoming(incoming),
        game_state(game_State) {
    domain_handlers[MAP] = [this](const ServerResponseDTO& response) {
        game_state.update_world(response.entities);
    };

    domain_handlers[MOVEMENT] = [this](const ServerResponseDTO& response) {
        game_state.update_entity(response.actor_id, response.pos_x, response.pos_y,
                                 response.action);
    };

    domain_handlers[SETTINGS] = [this](const ServerResponseDTO& response) {
        if (response.action == MULTIPLAYER) {
            set_title(response);
        }
    };

    domain_handlers[DECREASE_HP] = [this](const ServerResponseDTO& response) {
        game_state.update_entity_health(my_id, static_cast<uint8_t>(response.hp));
    };

    domain_handlers[SERVER_IMPULSE] = [this](const ServerResponseDTO& response) {
        if (response.action == TIME_UPDATE) {
            game_state.update_time(response.day, response.hour, response.minute);
        }
    };
}

void OutputHandler::set_title(const ServerResponseDTO& response) const {
    std::cout << "Codigo multiplayer: " << response.join_code << std::endl;
    window.SetTitle("Cliente Multijugador - Jugador " + std::to_string(my_id) +
                    " - Codigo: " + response.join_code);
}

void OutputHandler::process_messages() {
    ServerResponseDTO response;
    try {
        while (incoming.try_pop(response)) {
            auto it = domain_handlers.find(response.domain);

            if (it != domain_handlers.end()) {
                it->second(response);
            }
        }
    } catch (const ClosedQueue&) {
        std::cerr << "El servidor cerro la conexion\n";
        running = false;
    }
}
