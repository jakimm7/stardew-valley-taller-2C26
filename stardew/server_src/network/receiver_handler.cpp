#include "receiver_handler.h"

#include <exception>
#include <utility>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

ReceiverHandler::ReceiverHandler(GamesManager& games, Queue<ServerResponseDTO>& outgoing):
        games(games), outgoing(outgoing), lobby(games, outgoing), session(nullptr), player_id(0) {}

bool ReceiverHandler::handle(OperationDTO operation) {
    if (operation.domain == SESSION_ADMIN && operation.action == EXIT_CLIENT)
        return false;

    if (session != nullptr) {
        if (operation.domain != SESSION_ADMIN)
            handle_game_message(std::move(operation));
        return true;
    }

    if (operation.domain != SESSION_ADMIN)
        return true;  // en el lobby solo se aceptan mensajes de SESSION_ADMIN

    const EnterResult entered = lobby.handle(operation);
    session = entered.session;
    player_id = entered.player_id;
    return true;
}

void ReceiverHandler::disconnect() {
    if (session == nullptr)
        return;
    try {
        leave_game();
    } catch (const std::exception&) {
        // porque no se puede escapar nada
    }
}

void ReceiverHandler::handle_game_message(OperationDTO operation) {
    if (operation.domain == SETTINGS && operation.action == MULTIPLAYER) {
        enable_multiplayer();
        return;
    }
    if (operation.domain == SETTINGS && operation.action == EXIT_GAME) {
        leave_game();
        outgoing.push(
                ServerResponseDTO{.domain = SETTINGS, .action = EXIT_GAME, .status = STATUS_OK});
        return;
    }
    session->push_command(PlayerOperation{player_id, std::move(operation)});
}

void ReceiverHandler::enable_multiplayer() {
    ServerResponseDTO response{};
    response.domain = SETTINGS;
    response.action = MULTIPLAYER;
    response.status = STATUS_OK;
    response.join_code = session->enable_multiplayer();
    outgoing.push(response);
}

void ReceiverHandler::leave_game() {
    const uint16_t game_id = session->get_id();
    session->remove_player(player_id);
    session = nullptr;
    games.release_if_empty(game_id);
}
