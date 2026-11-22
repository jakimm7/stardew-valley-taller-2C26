#include "receiver_handler.h"

#include <exception>
#include <optional>
#include <utility>

#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

ReceiverHandler::ReceiverHandler(GamesManager& games, Queue<ServerResponseDTO>& outgoing):
        games(games),
        outgoing(outgoing),
        lobby(games, outgoing),
        session(nullptr),
        player_id(0) {
    settings_actions[MULTIPLAYER] = [this](const OperationDTO&) { enable_multiplayer(); };

    settings_actions[EXIT_GAME] = [this](const OperationDTO&) {
        leave_game();
        send_settings_response(EXIT_GAME);
    };

    for (uint8_t action: {PAUSE_GAME, RESUME_GAME}) {
        settings_actions[action] = [this](const OperationDTO& operation_dto) {
            session->push_command(PlayerOperation{player_id, operation_dto});
        };
    }
}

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

    if (std::optional<JoinedGame> joined = lobby.handle(operation)) {
        session = joined->session;
        player_id = joined->player_id;
    }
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
    if (operation.domain == SETTINGS) {
        auto it = settings_actions.find(operation.action);
        if (it == settings_actions.end())
            throw ProtocolError::unknown_action(SETTINGS, operation.action);
        it->second(operation);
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

void ReceiverHandler::send_settings_response(uint8_t action) {
    ServerResponseDTO response{};
    response.domain = SETTINGS;
    response.action = action;
    response.status = STATUS_OK;
    outgoing.push(response);
}

void ReceiverHandler::leave_game() {
    const uint16_t game_id = session->get_id();
    session->remove_player(player_id);
    session = nullptr;
    games.release_if_empty(game_id);
}
