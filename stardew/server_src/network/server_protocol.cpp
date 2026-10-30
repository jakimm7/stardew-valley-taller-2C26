#include "server_protocol.h"

#include <utility>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

ServerProtocol::ServerProtocol(Socket&& socket): protocol(std::move(socket)), serializer(protocol) {
    deserializers[SESSION_ADMIN] = std::make_unique<SessionAdmin_SD>(protocol);
    deserializers[MOVEMENT] = std::make_unique<Movement_SD>(protocol);
    deserializers[MAP] = std::make_unique<Map_SD>(protocol);
    deserializers[INTERACT] = std::make_unique<Interact_SD>(protocol);
    deserializers[CHAT] = std::make_unique<Chat_SD>(protocol);
    deserializers[SETTINGS] = std::make_unique<Settings_SD>(protocol);
    deserializers[DECREASE_HP] = std::make_unique<DecreaseLife_SD>(protocol);
}

OperationDTO ServerProtocol::receive_operation() {
    uint8_t domain = protocol.receive_uint8();
    return deserializers.at(domain)->deserialize();
}

void ServerProtocol::send_response(const ServerResponseDTO& response) {
    protocol.send_uint8(response.domain);
    serializer.serialize(response);
}

void ServerProtocol::shutdown() { protocol.shutdown(); }
