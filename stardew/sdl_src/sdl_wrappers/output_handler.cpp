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
        game_state.update_inventory(my_id, response.items);
    };


    domain_handlers[MOVEMENT] = [this](const ServerResponseDTO& response) {
        game_state.update_entity(my_id, response.pos_x, response.pos_y, response.action);
    };

    domain_handlers[SETTINGS] = [this](const ServerResponseDTO& response) {
        if (response.action == MULTIPLAYER) {
            set_title(response);
        }
    };

    domain_handlers[DECREASE_HP] = [this](const ServerResponseDTO& response) {
        game_state.update_entity_health(my_id, static_cast<uint8_t>(response.hp));
    };

    domain_handlers[DECREASE_ENERGY] = [this](const ServerResponseDTO& response) {
        game_state.update_entity_energy(my_id, static_cast<uint8_t>(response.energy));
    };

    domain_handlers[INCREASE_GOLD] = [this](const ServerResponseDTO& response) {
        game_state.update_entity_gold(my_id, static_cast<uint16_t>(response.gold));
    };

    domain_handlers[INTERACT] = [this](const ServerResponseDTO& response) {
        if (response.action == MERCHANT) {
            // Saludo del comerciante, o el error si estas lejos (ese viene sin nombre)
            if (!response.sender_name.empty())
                game_state.set_active_merchant(response.target_id);
            game_state.add_chat_message(response.sender_name.empty() ?
                                                response.message :
                                                response.sender_name + ": " + response.message);
            return;
        }
        if (response.action != BED)
            return;

        const bool slept = response.status == STATUS_OK;
        game_state.set_waiting_for_day(slept);
        game_state.add_chat_message(slept ? "Durmiendo... esperando a los demas" :
                                            response.message);
    };


    domain_handlers[SERVER_IMPULSE] = [this](const ServerResponseDTO& response) {
        if (response.action == TIME_UPDATE) {
            game_state.update_time(response.day, response.hour, response.minute);
        } else if (response.action == STATS_UPDATE) {
            game_state.update_entity_stats(response.actor_id, response.hp, response.energy,
                                           response.gold, response.unconscious);
            if (response.unconscious) {
                game_state.add_chat_message("Te desmayaste");
            }
        } else if (response.action == ENTITY_UPDATE) {
            game_state.update_entities(response.entities);
        } else if (response.action == CHAT_UPDATE) {
            game_state.add_chat_message(response.sender_name + ": " + response.message);
        }
    };

    domain_handlers[CHAT] = [this](const ServerResponseDTO& response) {
        if (response.action == MERCHANT_CHAT) {
            // Respuesta del comerciante a un "/comando": texto, oro e inventario actualizados
            game_state.add_chat_message(response.message);
            game_state.update_entity_gold(my_id, response.gold);
            game_state.update_inventory(my_id, response.items);
            return;
        }
        if (response.action != PLAYER_CHAT)
            return;
        if (response.status != STATUS_OK) {
            game_state.add_chat_message(response.message);
        } else if (response.sub_action == PRIVATE_CHAT) {
            game_state.add_chat_message("[privado] Vos -> " + response.receiver_name + ": " +
                                        response.message);
        } else {
            game_state.add_chat_message("Vos: " + response.message);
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
