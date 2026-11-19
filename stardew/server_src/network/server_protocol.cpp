#include "server_protocol.h"

#include <utility>

#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

ServerProtocol::ServerProtocol(Socket&& socket): protocol(std::move(socket)), serializer(protocol) {
    // Deserealizadores
    deserializers[SESSION_ADMIN] = std::make_unique<SessionAdmin_SD>(protocol);
    deserializers[MOVEMENT] = std::make_unique<Movement_SD>(protocol);
    deserializers[MAP] = std::make_unique<Map_SD>(protocol);
    deserializers[INTERACT] = std::make_unique<Interact_SD>(protocol);
    deserializers[CHAT] = std::make_unique<Chat_SD>(protocol);
    deserializers[SETTINGS] = std::make_unique<Settings_SD>(protocol);
    deserializers[DECREASE_HP] = std::make_unique<DecreaseLife_SD>(protocol);
    deserializers[DECREASE_ENERGY] = std::make_unique<DecreaseEnergy_SD>(protocol);
    deserializers[INCREASE_GOLD] = std::make_unique<IncreaseGold_SD>(protocol);

    // Serealizadores
    serializers[SESSION_ADMIN] = std::make_unique<SessionAdmin_SS>(protocol);
    serializers[MOVEMENT] = std::make_unique<Movement_SS>(protocol);
    serializers[MAP] = std::make_unique<Map_SS>(protocol);
    serializers[INTERACT] = std::make_unique<Interact_SS>(protocol);
    serializers[CHAT] = std::make_unique<Chat_SS>(protocol);
    serializers[SETTINGS] = std::make_unique<Settings_SS>(protocol);
    serializers[SERVER_IMPULSE] = std::make_unique<ServerImpulse_SS>(protocol);
    serializers[DECREASE_HP] = std::make_unique<DecreaseLife_SS>(protocol);
    serializers[DECREASE_ENERGY] = std::make_unique<DecreaseEnergy_SS>(protocol);
    serializers[INCREASE_GOLD] = std::make_unique<IncreaseGold_SS>(protocol);
}

OperationDTO ServerProtocol::receive_operation() {
    uint8_t domain = protocol.receive_uint8();
    auto it = deserializers.find(domain);
    if (it == deserializers.end())
        throw ProtocolError::unknown_domain(domain);
    return it->second->deserialize(domain);
}

void ServerProtocol::send_response(const ServerResponseDTO& response) {
    auto it = serializers.find(response.domain);
    if (it == serializers.end())
        throw ProtocolError::unknown_domain(response.domain);

    try {
        protocol.send_uint8(response.domain);
        it->second->serialize(response);
    } catch (...) {
        protocol.discard_pending();
        throw;
    }
    protocol.flush();
}



void ServerProtocol::shutdown() { protocol.shutdown(); }
