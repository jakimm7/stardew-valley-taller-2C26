#include "client_protocol.h"

#include <utility>

#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

ClientProtocol::ClientProtocol(Socket&& socket): protocol(std::move(socket)) {
    serializers[SESSION_ADMIN] = std::make_unique<SessionAdmin_CS>(protocol);
    serializers[MOVEMENT] = std::make_unique<Movement_CS>(protocol);
    serializers[MAP] = std::make_unique<Map_CS>(protocol);
    serializers[INTERACT] = std::make_unique<Interact_CS>(protocol);
    serializers[CHAT] = std::make_unique<Chat_CS>(protocol);
    serializers[SETTINGS] = std::make_unique<Settings_CS>(protocol);
    serializers[DECREASE_HP] = std::make_unique<DecreaseLife_CS>(protocol);
    serializers[DECREASE_ENERGY] = std::make_unique<DecreaseEnergy_CS>(protocol);
    serializers[INCREASE_GOLD] = std::make_unique<IncreaseGold_CS>(protocol);

    deserializers[SESSION_ADMIN] = std::make_unique<SessionAdmin_CD>(protocol);
    deserializers[MOVEMENT] = std::make_unique<Movement_CD>(protocol);
    deserializers[MAP] = std::make_unique<Map_CD>(protocol);
    deserializers[INTERACT] = std::make_unique<Interact_CD>(protocol);
    deserializers[CHAT] = std::make_unique<Chat_CD>(protocol);
    deserializers[SETTINGS] = std::make_unique<Settings_CD>(protocol);
    deserializers[DECREASE_HP] = std::make_unique<DecreaseLife_CD>(protocol);
    deserializers[DECREASE_ENERGY] = std::make_unique<DecreaseEnergy_CD>(protocol);
    deserializers[INCREASE_GOLD] = std::make_unique<IncreaseGold_CD>(protocol);
    deserializers[SERVER_IMPULSE] = std::make_unique<ServerImpulse_CD>(protocol);
}

void ClientProtocol::send_operation(const OperationDTO& operation_dto) {
    auto it = serializers.find(operation_dto.domain);
    if (it == serializers.end())
        throw ProtocolError::unknown_domain(operation_dto.domain);

    try {
        protocol.send_uint8(operation_dto.domain);
        it->second->serialize(operation_dto);
    } catch (...) {
        protocol.discard_pending();
        throw;
    }
    protocol.flush();
}

ServerResponseDTO ClientProtocol::receive_operation_response() {
    uint8_t domain = protocol.receive_uint8();
    auto it = deserializers.find(domain);
    if (it == deserializers.end())
        throw ProtocolError::unknown_domain(domain);
    return it->second->deserialize(domain);
}

void ClientProtocol::shutdown() { protocol.shutdown(); }
