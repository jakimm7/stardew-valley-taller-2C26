#include "server_receiver.h"

#include <iostream>
#include <utility>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

ServerReceiver::ServerReceiver(ServerProtocol& protocol, GamesManager& games,
                               Queue<ServerResponseDTO>& responses_queue, uint16_t client_id):
        protocol(protocol),
        responses_queue(responses_queue),
        client_id(client_id),
        lobby(games, responses_queue),
        session(nullptr),
        player_id(0) {}

void ServerReceiver::run() {
    try {
        while (should_keep_running()) {
            handle(protocol.receive_operation());
        }
    } catch (const ConnectionClosed&) {
        // El cliente se fue (o cerramos nosotros): salida normal.
    } catch (const std::exception& e) {
        if (should_keep_running())
            std::cerr << "ServerReceiver (cliente " << client_id << "): " << e.what() << "\n";
    }
    // Desconexion sin pasar por el boton de salir (lo sacamos de la partida).
    if (session != nullptr) {
        try {
            leave_game();
        } catch (const std::exception&) {
            // porque no se puede escapar nada
        }
    }
}

void ServerReceiver::handle(OperationDTO operation) {
    if (session != nullptr) {
        handle_game_message(std::move(operation));
        return;
    }
    if (operation.domain == SESSION_ADMIN && operation.action == EXIT_CLIENT) {
        stop();  // el cliente se va desde el lobby: termina el loop
        return;
    }
    if (std::optional<JoinedGame> joined = lobby.handle(operation)) {
        session = joined->session;
        player_id = joined->player_id;
    }
}

void ServerReceiver::handle_game_message(OperationDTO operation) {
    if (operation.domain == SETTINGS && operation.action == MULTIPLAYER) {
        enable_multiplayer();
        return;
    }
    if (operation.domain == SETTINGS && operation.action == EXIT_GAME) {
        leave_game();
        send_settings_response(EXIT_GAME, 0);
        return;
    }
    if (operation.domain == SETTINGS &&
        (operation.action == SOUND_CONTROL || operation.action == MUSIC_CONTROL)) {
        send_settings_response(operation.action, operation.sub_action);
        return;
    }
    session->push_command(PlayerOperation{player_id, std::move(operation)});
}

void ServerReceiver::enable_multiplayer() {
    ServerResponseDTO response{};
    response.domain = SETTINGS;
    response.action = MULTIPLAYER;
    response.status = STATUS_OK;
    response.join_code = session->enable_multiplayer();
    responses_queue.push(response);
}

void ServerReceiver::send_settings_response(uint8_t action, uint8_t sub_action) {
    ServerResponseDTO response{};
    response.domain = SETTINGS;
    response.action = action;
    response.status = STATUS_OK;
    response.sub_action = sub_action;
    responses_queue.push(response);
}

void ServerReceiver::leave_game() {
    session->remove_player(player_id);
    session = nullptr;
}