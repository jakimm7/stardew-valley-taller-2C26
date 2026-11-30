#include "output_handler.h"

#include <iostream>
#include <sstream>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

OutputHandler::OutputHandler(int id_jugador, SDL2pp::Window& window, std::atomic<bool>& running,
                             Queue<ServerResponseDTO>& incoming, GameState& game_State):
        my_id(id_jugador),
        window(window),
        running(running),
        incoming(incoming),
        game_state(game_State) {
    set_movement_handler();
    set_map_handler();
    set_settings_handler();
    set_interact_handler();
    set_server_impulse_handler();
    set_chat_handler();
}

void OutputHandler::set_map_handler() {
    domain_handlers[MAP] = [this](const ServerResponseDTO& response) {
        game_state.set_current_zone(response.action);
        game_state.update_world(response.entities);
        game_state.update_inventory(my_id, response.items);
    };
}

void OutputHandler::set_movement_handler() {
    domain_handlers[MOVEMENT] = [this](const ServerResponseDTO& response) {
        game_state.update_entity_position(my_id, response.pos_x, response.pos_y, response.action);
    };
}

void OutputHandler::set_settings_handler() {
    domain_handlers[SETTINGS] = [this](const ServerResponseDTO& response) {
        if (response.action == MULTIPLAYER) {
            set_title(response);
        }
    };
}

void OutputHandler::set_interact_chest_handler(const ServerResponseDTO& response) {
    if (response.action == CHEST) {
        if (response.status == STATUS_OK) {
            game_state.update_inventory(my_id, response.items);
            game_state.open_chest(response.target_id, response.chest_items);
        } else {
            game_state.add_chat_message(response.message);
        }
        return;
    }
}

void OutputHandler::merchant_dialogue(const ServerResponseDTO& response) {
    const std::string marker = " Comandos:";
    const size_t marker_position = response.message.find(marker);
    const std::string greeting = response.message.substr(0, marker_position);
    std::vector<std::string> commands;
    if (marker_position != std::string::npos) {
        std::istringstream command_stream(response.message.substr(marker_position + marker.size()));
        std::string command;
        std::string current_command;
        while (command_stream >> command) {
            if (!command.empty() && command.front() == '/') {
                if (!current_command.empty())
                    commands.push_back(current_command);
                current_command = command;
            } else if (!current_command.empty()) {
                current_command += " " + command;
            }
        }
        if (!current_command.empty())
            commands.push_back(current_command);
    }
    game_state.open_merchant(response.target_id, response.sender_name, greeting, commands);
}

void OutputHandler::set_interact_merchant_handler(const ServerResponseDTO& response) {
    if (response.action == MERCHANT) {
        if (!response.sender_name.empty()) {
            merchant_dialogue(response);
        } else {
            game_state.add_chat_message(response.message);
        }
        return;
    }
}

void OutputHandler::set_interact_inventory_handler(const ServerResponseDTO& response) {
    if (response.action == INVENTORY) {
        if (response.status == STATUS_OK)
            game_state.start_tool_swing();
        game_state.update_inventory(my_id, response.items);
        if (response.status == STATUS_OK && response.sub_action == CROP_WATERED)
            game_state.set_water_flag();
        if (response.status == STATUS_OK && response.sub_action == SOIL_TILLED)
            game_state.set_till_flag();
        if (response.status == STATUS_OK && response.sub_action == COW_MILKED)
            game_state.set_milk_flag();
        if (response.status == STATUS_OK &&
            (response.sub_action == MINERAL_ROCK_HIT || response.sub_action == MINERAL_DISCOVERED ||
             response.sub_action == CROP_HARVESTED)) {
            game_state.set_cut_flag();
            if (response.sub_action == MINERAL_DISCOVERED)
                game_state.set_discover_mineral_flag();
        }
        if (response.status == STATUS_OK && !response.message.empty())
            game_state.add_chat_message(response.message);
        return;
    }
}

void OutputHandler::set_interact_bed_handler(const ServerResponseDTO& response) {
    if (response.action == WARP && response.status != STATUS_OK) {
        game_state.add_chat_message(response.message);
        return;
    }
    if (response.action == BED) {
        game_state.add_chat_message(response.status == STATUS_OK ?
                                            "Durmiendo... esperando a los demas" :
                                            response.message);
        return;
    }
}

void OutputHandler::set_interact_decoration_handler(const ServerResponseDTO& response) {
    if (response.action == DECORATION) {
        game_state.update_inventory(my_id, response.items);
        if (!response.message.empty())
            game_state.add_chat_message(response.message);
    }
}

void OutputHandler::set_interact_player_handler(const ServerResponseDTO& response) {
    if (response.action == PLAYER) {
        game_state.update_inventory(my_id, response.items);
        game_state.add_chat_message(response.message);
        if (response.status == STATUS_OK &&
            (response.sub_action == GIFT_ACCEPT || response.sub_action == GIFT_REJECT))
            game_state.close_gift_offer();
        else if (response.status != STATUS_OK &&
                 (response.sub_action == GIFT_ACCEPT || response.sub_action == GIFT_REJECT))
            game_state.set_gift_offer_error(response.message);
        return;
    }
}

void OutputHandler::set_interact_community_center_handler(const ServerResponseDTO& response) {
    if (response.action != COMMUNITY_CENTER)
        return;
    game_state.update_entity_gold(my_id, response.gold);
    game_state.update_inventory(my_id, response.items);
    game_state.set_bundles(response.bundles);
    if (response.sub_action == CC_STATUS && response.status == STATUS_OK)
        game_state.open_bundles_panel();
    std::istringstream lines(response.message);
    std::string line;
    while (std::getline(lines, line)) game_state.add_chat_message(line);
}

void OutputHandler::set_interact_loot_handler(const ServerResponseDTO& response) {
    if (response.action == LOOT && response.status == STATUS_OK) {
        game_state.update_inventory(my_id, response.items);
    }
}

void OutputHandler::set_interact_handler() {
    domain_handlers[INTERACT] = [this](const ServerResponseDTO& response) {
        set_interact_chest_handler(response);
        set_interact_merchant_handler(response);
        set_interact_inventory_handler(response);
        set_interact_bed_handler(response);
        set_interact_player_handler(response);
        set_interact_decoration_handler(response);
        set_interact_community_center_handler(response);
        set_interact_loot_handler(response);
        return;
    };
}

void OutputHandler::set_server_impulse_stats_update_handler(const ServerResponseDTO& response) {
    if (response.action == STATS_UPDATE) {
        game_state.update_entity_stats(response.actor_id, response.hp, response.energy,
                                       response.gold, response.unconscious);
        if (response.unconscious) {
            game_state.add_chat_message("Te desmayaste");
        }
    }
}

void OutputHandler::set_server_impulse_gift_handler(const ServerResponseDTO& response) {
    if (response.action == GIFT_OFFERED) {
        if (!response.items.empty())
            game_state.open_gift_offer(GiftOffer{.giver_id = response.actor_id,
                                                 .giver_name = response.sender_name,
                                                 .item = response.items[0],
                                                 .message = response.message,
                                                 .error_message = {}});
        game_state.add_chat_message(response.message);
    }

    if (response.action == GIFT_RESULT) {
        game_state.update_inventory(my_id, response.items);
        game_state.add_chat_message(response.message);
        game_state.close_gift_offer();
    }
}

void OutputHandler::set_server_impulse_handler() {
    domain_handlers[SERVER_IMPULSE] = [this](const ServerResponseDTO& response) {
        if (response.action == TIME_UPDATE) {
            game_state.update_time(response.day, response.hour, response.minute);
        }

        set_server_impulse_stats_update_handler(response);

        if (response.action == ENTITY_UPDATE) {
            game_state.update_entities(response.entities);
        }
        if (response.action == LOOT_UPDATE) {
            game_state.set_loot(response.loot);
        }
        if (response.action == PLAYERS_LOCATION) {
            game_state.set_player_locations(response.locations);
        }
        if (response.action == INVENTORY_UPDATE) {
            game_state.update_inventory(my_id, response.items);
        }
        if (response.action == CENTER_COMPLETED) {
            game_state.open_endgame(response);
            game_state.add_chat_message(response.message);
        }
        if (response.action == CHAT_UPDATE) {
            game_state.add_chat_message(response.sender_name, response.message,
                                        response.sub_action == PRIVATE_CHAT,
                                        response.actor_id == my_id);
        }
        if (response.action == HINT_UPDATE) {
            game_state.set_interaction_hint(response.sub_action);
        }

        set_server_impulse_gift_handler(response);
    };
}

void OutputHandler::set_chat_handler() {
    domain_handlers[CHAT] = [this](const ServerResponseDTO& response) {
        if (response.action == MERCHANT_CHAT) {
            game_state.update_entity_gold(my_id, response.gold);
            game_state.update_inventory(my_id, response.items);
            if (response.status == STATUS_OK && response.sub_action == MERCHANT_REPLY_CATALOG)
                game_state.set_merchant_catalog(response.target_id, response.message,
                                                response.catalog);
            else
                game_state.add_chat_message(response.message);
            return;
        }

        if (response.action != PLAYER_CHAT)
            return;

        if (response.status != STATUS_OK) {
            game_state.add_chat_message(response.message);
        } else if (response.sub_action == PRIVATE_CHAT) {
            game_state.add_chat_message("Vos -> " + response.receiver_name, response.message, true,
                                        response.actor_id == my_id);
        } else {
            game_state.add_chat_message("Vos", response.message, false, response.actor_id == my_id);
        }
    };
}

void OutputHandler::set_title(const ServerResponseDTO& response) const {
    std::cout << "Codigo multiplayer: " << response.join_code << std::endl;
    game_state.set_multiplayer_code(response.join_code);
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
        std::cerr << "El servidor cerro la conexión\n";
        running = false;
    }
}
