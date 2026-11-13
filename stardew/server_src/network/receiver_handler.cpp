#include "receiver_handler.h"

#include <exception>
#include <optional>
#include <utility>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

ReceiverHandler::ReceiverHandler(GamesManager& games, Queue<ServerResponseDTO>& responses_queue):
        games(games),
        responses_queue(responses_queue),
        lobby(games, responses_queue),
        session(nullptr),
        player_id(0) {
    settings_actions[MULTIPLAYER] = [this](const OperationDTO&) { enable_multiplayer(); };

    settings_actions[EXIT_GAME] = [this](const OperationDTO&) {
        leave_game();
        send_settings_response(EXIT_GAME, 0);
    };

    settings_actions[PAUSE_GAME] = [this](const OperationDTO& operation) {
        session->push_command(PlayerOperation{player_id, operation});
    };
    settings_actions[RESUME_GAME] = [this](const OperationDTO& operation) {
        session->push_command(PlayerOperation{player_id, operation});
    };

    for (uint8_t action: {SOUND_CONTROL, MUSIC_CONTROL}) {
        settings_actions[action] = [this, action](const OperationDTO& operation) {
            send_settings_response(action, operation.sub_action);
        };
    }
}

bool ReceiverHandler::handle(OperationDTO operation) {
    if (session != nullptr) {
        handle_game_message(std::move(operation));
        return true;
    }
    if (operation.domain != SESSION_ADMIN)
        return true;  // en el lobby solo se aceptan mensajes de SESSION_ADMIN

    if (operation.action == EXIT_CLIENT)
        return false;  // el cliente se va desde el lobby: termina el loop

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
        settings_actions.at(operation.action)(operation);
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
    responses_queue.push(response);
}

void ReceiverHandler::send_settings_response(uint8_t action, uint8_t sub_action) {
    ServerResponseDTO response{};
    response.domain = SETTINGS;
    response.action = action;
    response.status = STATUS_OK;
    response.sub_action = sub_action;
    responses_queue.push(response);
}

void ReceiverHandler::leave_game() {
    const uint16_t game_id = session->get_id();
    session->remove_player(player_id);
    session = nullptr;
    games.release_if_empty(game_id);
}
