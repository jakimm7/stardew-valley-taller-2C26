#include "lobby_handler.h"

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

LobbyHandler::LobbyHandler(GamesManager& games, Queue<ServerResponseDTO>& responses_queue):
        games(games), responses_queue(responses_queue) {}

std::optional<JoinedGame> LobbyHandler::handle(const OperationDTO& operation) {
    if (!operation.player_name.empty())
        player_name = operation.player_name;

    if (operation.domain != SESSION_ADMIN)
        return std::nullopt;

    switch (operation.action) {
        case CREATE_GAME:
            return create_game(operation);
        case JOIN_GAME:
            return join_game(operation);
        case LOAD_GAME:
            return load_game(operation);
        case LIST_MAPS:
            list_maps();
            return std::nullopt;
        case LIST_GAMES:
            list_games();
            return std::nullopt;
        default:
            respond_error(operation.domain, operation.action, "Accion de sesion desconocida");
            return std::nullopt;
    }
}

std::optional<JoinedGame> LobbyHandler::create_game(const OperationDTO& operation) {
    if (operation.skin.size() > SKIN_LAYER_COUNT) {
        respond_error(SESSION_ADMIN, CREATE_GAME, "Aspecto invalido");
        return std::nullopt;
    }
    if (!games.is_valid_map(operation.map_id)) {
        respond_error(SESSION_ADMIN, CREATE_GAME, "Mapa invalido");
        return std::nullopt;
    }
    GameSession& game = games.create_game(operation.game_name, operation.map_id);
    return enter(game, CREATE_GAME, operation.skin);
}

std::optional<JoinedGame> LobbyHandler::join_game(const OperationDTO& operation) {
    if (operation.skin.size() > SKIN_LAYER_COUNT) {
        respond_error(SESSION_ADMIN, JOIN_GAME, "Aspecto invalido");
        return std::nullopt;
    }
    GameSession* game = games.find_by_join_code(operation.join_code);
    if (game == nullptr || !game->is_multiplayer()) {
        respond_error(SESSION_ADMIN, JOIN_GAME, "Codigo de partida invalido");
        return std::nullopt;
    }
    return enter(*game, JOIN_GAME, operation.skin);
}

std::optional<JoinedGame> LobbyHandler::load_game(const OperationDTO& operation) {
    GameSession* game = games.find_by_id(operation.target_id);
    if (game == nullptr) {
        respond_error(SESSION_ADMIN, LOAD_GAME, "La partida no existe");
        return std::nullopt;
    }
    return enter(*game, LOAD_GAME, std::vector<SkinLayerDTO> {});
}

std::optional<JoinedGame> LobbyHandler::enter(GameSession& game, uint8_t action, std::vector<SkinLayerDTO> skin) {
    // add_player valida (llena, nombre repetido, no participo), asigna el player_id,
    // responde OK por responses_queue y registra la cola en el ClientsManager de la sesion.
    JoinResult result = game.add_player(player_name, skin, action, responses_queue);
    if (!result.accepted) {
        respond_error(SESSION_ADMIN, action, result.error);
        return std::nullopt;
    }
    return JoinedGame{&game, result.player_id};
}

void LobbyHandler::list_maps() {
    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = LIST_MAPS;
    response.status = STATUS_OK;
    response.maps = games.list_maps();
    responses_queue.push(response);
}

void LobbyHandler::list_games() {
    ServerResponseDTO response{};
    response.domain = SESSION_ADMIN;
    response.action = LIST_GAMES;
    response.status = STATUS_OK;
    response.games = games.list_games(player_name);
    responses_queue.push(response);
}

void LobbyHandler::respond_error(uint8_t domain, uint8_t action, const std::string& message) {
    ServerResponseDTO response{};
    response.domain = domain;
    response.action = action;
    response.status = STATUS_ERROR;
    response.message = message;
    responses_queue.push(response);
}
