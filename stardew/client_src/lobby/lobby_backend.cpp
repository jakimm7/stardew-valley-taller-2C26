#include "lobby_backend.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"
#include "../../common_src/socket.h"
#include "../../common_src/world_map_io.h"

using namespace Protocol_constants;


lobby_backend::lobby_backend(std::unique_ptr<ClientProtocol> connected):
        protocol(std::move(connected)) {}

void lobby_backend::connectToServer(const std::string& ip, const std::string& port) {
    disconnect();
    protocol = std::make_unique<ClientProtocol>(Socket(ip.c_str(), port.c_str()));
}

std::vector<MapInfoDTO> lobby_backend::getMapList() {
    OperationDTO operation{.domain = SESSION_ADMIN, .action = LIST_MAPS};
    ServerResponseDTO reply = send_request(operation);
    return std::move(reply.maps);
}

std::vector<GameInfoDTO> lobby_backend::getRoomList(const std::string& char_name) {
    OperationDTO operation{.domain = SESSION_ADMIN, .action = LIST_GAMES, .player_name = char_name};
    ServerResponseDTO reply = send_request(operation);
    return std::move(reply.games);
}

JoinResults lobby_backend::createRoom(const std::string& char_name, const std::string& game_name,
                                      uint8_t map_id, const std::vector<SkinLayerDTO>& skin) {
    OperationDTO operation{.domain = SESSION_ADMIN,
                           .action = CREATE_GAME,
                           .game_name = game_name,
                           .player_name = char_name,
                           .map_id = map_id};
    operation.skin = skin;
    return to_join_results(send_request(operation));
}

JoinResults lobby_backend::joinRoom(const std::string& join_code, const std::string& char_name,
                                    const std::vector<SkinLayerDTO>& skin) {
    OperationDTO operation{.domain = SESSION_ADMIN,
                           .action = JOIN_GAME,
                           .join_code = join_code,
                           .player_name = char_name};
    operation.skin = skin;
    return to_join_results(send_request(operation));
}

JoinResults lobby_backend::loadRoom(uint16_t game_id) {
    OperationDTO operation{.domain = SESSION_ADMIN, .action = LOAD_GAME, .target_id = game_id};
    return to_join_results(send_request(operation));
}

bool lobby_backend::isConnected() const { return protocol != nullptr; }

std::unique_ptr<ClientProtocol> lobby_backend::releaseProtocol() {
    require_connection();
    return std::move(protocol);
}

WorldMap lobby_backend::takeWorldMap() { return std::move(world_map); }

void lobby_backend::notifyExitClient() {
    if (isConnected()) {
        try {
            protocol->send_operation(OperationDTO{.domain = SESSION_ADMIN, .action = EXIT_CLIENT});
        } catch (std::exception& e) {}
    }
    disconnect();
}

void lobby_backend::disconnect() { protocol.reset(); }

ServerResponseDTO lobby_backend::send_request(const OperationDTO& operation) {
    require_connection();
    try {
        protocol->send_operation(operation);
        ServerResponseDTO reply = protocol->receive_operation_response();
        if (reply.domain != SESSION_ADMIN || reply.action != operation.action)
            throw ProtocolError("se pidio la accion " + std::to_string(operation.action) +
                                " y llego el dominio " + std::to_string(reply.domain));
        return reply;
    } catch (const ProtocolError&) {
        disconnect();
        throw;
    }
}


JoinResults lobby_backend::to_join_results(const ServerResponseDTO& reply) {
    JoinResults result;
    result.ok = (reply.status == STATUS_OK);
    result.message = reply.message;
    if (result.ok) {
        result.game_id = reply.target_id;
        result.player_id = reply.actor_id;
        result.map_id = reply.map_id;
        result.skin = reply.skin;
        world_map = WorldMapIO::load_from_string(reply.map_data);
    }
    return result;
}

void lobby_backend::require_connection() const {
    if (!isConnected()) {
        throw std::logic_error("el lobby no tiene una conexión con el servidor");
    }
}
