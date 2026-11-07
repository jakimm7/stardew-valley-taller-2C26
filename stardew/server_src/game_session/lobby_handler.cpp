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
        return fail_response(operation.action, UNKOWN_SESSION_ACT);
    return action->second(operation);
}

std::optional<JoinedGame> LobbyHandler::create_game(const OperationDTO& operation) {
    if (!games.is_valid_map(operation.map_id))
        return fail_response(CREATE_GAME, INVALID_MAP);

    GameSession& game = games.create_game(operation.game_name, operation.map_id);
    return enter(game, CREATE_GAME, operation.skin);
}

std::optional<JoinedGame> LobbyHandler::join_game(const OperationDTO& operation) {
    GameSession* game = games.find_by_join_code(operation.join_code);
    if (game == nullptr || !game->is_multiplayer())
        return fail_response(JOIN_GAME, INVALID_JOIN_CODE);

    return enter(*game, JOIN_GAME, operation.skin);
}

std::optional<JoinedGame> LobbyHandler::load_game(const OperationDTO& operation) {
    GameSession* game = games.find_by_id(operation.target_id);
    if (game == nullptr)
        return fail_response(LOAD_GAME, GAME_NOT_EXISTS);

    return enter(*game, LOAD_GAME, {});  // la skin sale de lo guardado en la sesion
}

std::optional<JoinedGame> LobbyHandler::enter(GameSession& game, uint8_t action,
                                              const std::vector<SkinLayerDTO>& skin) {
    // add_player valida (llena, nombre repetido, no participo), asigna el player_id,
    // responde OK por responses_queue y registra la cola en el ClientsManager de la sesion.
    JoinResult result = game.add_player(player_name, skin, action, responses_queue);
    if (!result.accepted)
        return fail_response(action, result.error);

    return JoinedGame{&game, result.player_id};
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
