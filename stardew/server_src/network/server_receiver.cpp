#include "server_receiver.h"

#include <iostream>

#include "../../common_src/connection_closed.h"
#include "../../common_src/liberror.h"
#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;

ServerReceiver::ServerReceiver(ServerProtocol& protocol, Queue<ServerResponseDTO>& sender_queue,
                               GamesManager& games_manager)
    : protocol(protocol),
      sender_queue(sender_queue),
      games_manager(games_manager),
      session(nullptr),
      player_id(0),
      client_exited(false) {}

void ServerReceiver::run() {
    try {
        while (should_keep_running() && !client_exited) {
            OperationDTO operation = protocol.receive_operation();
            if (operation.domain == SESSION_ADMIN && operation.action == EXIT_CLIENT)
                client_exited = true;
            else if (session == nullptr)
                handle_lobby(operation);
            else
                handle_in_game(operation);
        }
    } catch (const ConnectionClosed&) {
    } catch (const ClosedQueue&) {
    } catch (const LibError&) {
    } catch (const std::exception& e) {
        std::cerr << "ServerReceiver: " << e.what() << "\n";
    }

    leave_game();
    protocol.shutdown();
    sender_queue.close();
}

void ServerReceiver::handle_lobby(const OperationDTO& operation) {
    if (operation.domain != SESSION_ADMIN)
        return;

    switch (operation.action) {
        case LIST_MAPS: {
            ServerResponseDTO response{};
            response.domain = SESSION_ADMIN;
            response.action = LIST_MAPS;
            response.maps = games_manager.list_maps();
            sender_queue.push(response);
            break;
        }
        case LIST_GAMES:
            list_games(operation);
            break;
        case CREATE_GAME:
            create_game(operation);
            break;
        case JOIN_GAME:
            join_game(operation);
            break;
        case LOAD_GAME:
            load_game(operation);
            break;
    }
}

void ServerReceiver::handle_in_game(const OperationDTO& operation) {
    switch (operation.domain) {
        case SESSION_ADMIN:
            return;
        case SETTINGS:
            handle_settings(operation);
            return;
        default:
            session->push_command(PlayerOperation{player_id, operation});
    }
}

void ServerReceiver::handle_settings(const OperationDTO& operation) {
    switch (operation.action) {
        case MULTIPLAYER: {
            ServerResponseDTO response{};
            response.domain = SETTINGS;
            response.action = MULTIPLAYER;
            response.status = STATUS_OK;
            response.join_code = session->enable_multiplayer();
            sender_queue.push(response);
            break;
        }
        case EXIT_GAME:
            leave_game();
            send_settings_response(EXIT_GAME, 0);
            break;
        case SOUND_CONTROL:
        case MUSIC_CONTROL:
            send_settings_response(operation.action, operation.sub_action);
            break;
    }
}

void ServerReceiver::list_games(const OperationDTO& operation) {
    lobby_player_name = operation.player_name;
    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = LIST_GAMES;
    response.games = games_manager.list_games(operation.player_name);
    sender_queue.push(response);
}

void ServerReceiver::create_game(const OperationDTO& operation) {
    if (!games_manager.is_valid_map(operation.map_id)) {
        send_session_error(CREATE_GAME, "El mapa elegido no existe");
        return;
    }
    GameSession& created = games_manager.create_game(operation.game_name, operation.map_id);
    enter_game(created, operation.player_name, CREATE_GAME);
}

void ServerReceiver::join_game(const OperationDTO& operation) {
    GameSession* target = games_manager.find_by_join_code(operation.join_code);
    if (target == nullptr || !target->is_multiplayer()) {
        send_session_error(JOIN_GAME, "No existe una partida multijugador con ese codigo");
        return;
    }
    enter_game(*target, operation.player_name, JOIN_GAME);
}

void ServerReceiver::load_game(const OperationDTO& operation) {
    if (lobby_player_name.empty()) {
        send_session_error(LOAD_GAME, "Primero hay que listar las partidas");
        return;
    }
    GameSession* target = games_manager.find_by_id(operation.target_id);
    if (target == nullptr) {
        send_session_error(LOAD_GAME, "La partida no existe");
        return;
    }
    enter_game(*target, lobby_player_name, LOAD_GAME);
}

void ServerReceiver::enter_game(GameSession& target, const std::string& player_name,
                                uint8_t action) {
    JoinResult result = target.add_player(player_name, action, sender_queue);
    if (!result.accepted) {
        send_session_error(action, result.error);
        return;
    }
    session = &target;
    player_id = result.player_id;
}

void ServerReceiver::leave_game() {
    if (session == nullptr)
        return;
    session->remove_player(player_id);
    session = nullptr;
}

void ServerReceiver::send_session_error(uint8_t action, const std::string& message) {
    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = action;
    response.status = STATUS_ERROR;
    response.message = message;
    sender_queue.push(response);
}

void ServerReceiver::send_settings_response(uint8_t action, uint8_t sub_action) {
    ServerResponseDTO response{};
    response.domain = SETTINGS;
    response.action = action;
    response.status = STATUS_OK;
    response.sub_action = sub_action;
    sender_queue.push(response);
}
