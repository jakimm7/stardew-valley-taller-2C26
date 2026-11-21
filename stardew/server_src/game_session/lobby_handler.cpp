#include "lobby_handler.h"

#include "../../common_src/protocol_constants.h"
#include "../../common_src/responses_msg.h"

using namespace Protocol_constants;
using namespace ResponsesMsg;

LobbyHandler::LobbyHandler(GamesManager& games, Queue<ServerResponseDTO>& responses_queue):
        games(games), responses_queue(responses_queue) {
    actions[CREATE_GAME] = [this](const OperationDTO& operation) { return create_game(operation); };
    actions[JOIN_GAME] = [this](const OperationDTO& operation) { return join_game(operation); };
    actions[LOAD_GAME] = [this](const OperationDTO& operation) { return load_game(operation); };
    actions[LIST_MAPS] = [this](const OperationDTO&) { return list_maps(); };
    actions[LIST_GAMES] = [this](const OperationDTO&) { return list_games(); };
}

std::optional<JoinedGame> LobbyHandler::handle(const OperationDTO& operation) {
    // LOAD_GAME no trae el nombre: se usa el ultimo que mando el cliente.
    if (!operation.player_name.empty())
        player_name = operation.player_name;

    auto action = actions.find(operation.action);
    if (action == actions.end())
        return fail_response(operation.action, UNKNOWN_SESSION_ACTION);
    return action->second(operation);
}

std::optional<JoinedGame> LobbyHandler::create_game(const OperationDTO& operation) {
    if (!games.is_valid_map(operation.map_id))
        return fail_response(CREATE_GAME, INVALID_MAP);

    return joined_or_fail(CREATE_GAME,
                          games.create_and_enter(operation.game_name, operation.map_id,
                                                 player_name, operation.skin, responses_queue));
}

std::optional<JoinedGame> LobbyHandler::join_game(const OperationDTO& operation) {
    return joined_or_fail(JOIN_GAME, games.join_and_enter(operation.join_code, player_name,
                                                          operation.skin, responses_queue));
}

std::optional<JoinedGame> LobbyHandler::load_game(const OperationDTO& operation) {
    // la skin sale de lo guardado en la sesion
    return joined_or_fail(LOAD_GAME,
                          games.load_and_enter(operation.target_id, player_name, responses_queue));
}

std::optional<JoinedGame> LobbyHandler::joined_or_fail(uint8_t action, const EnterResult& entered) {
    if (entered.session == nullptr)
        return fail_response(action, entered.error);
    return JoinedGame{entered.session, entered.player_id};
}

std::optional<JoinedGame> LobbyHandler::list_maps() {
    ServerResponseDTO response = ok_response(LIST_MAPS);
    response.maps = games.list_maps();
    responses_queue.push(response);
    return std::nullopt;
}

std::optional<JoinedGame> LobbyHandler::list_games() {
    ServerResponseDTO response = ok_response(LIST_GAMES);
    response.games = games.list_games(player_name);
    responses_queue.push(response);
    return std::nullopt;
}

ServerResponseDTO LobbyHandler::ok_response(uint8_t action) const {
    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = action;
    response.status = STATUS_OK;
    return response;
}

std::optional<JoinedGame> LobbyHandler::fail_response(uint8_t action, const std::string& message) {
    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = action;
    response.status = STATUS_ERROR;
    response.message = message;
    responses_queue.push(response);
    return std::nullopt;
}
