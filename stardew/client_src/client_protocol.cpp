#include "client_protocol.h"

#include <utility>

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

ClientProtocol::ClientProtocol(Socket&& socket): protocol(std::move(socket)) {
    serializers[SESSION_ADMIN] = std::make_unique<SessionAdmin_CS>(protocol);
    serializers[MOVEMENT] = std::make_unique<Movement_CS>(protocol);
    serializers[MAP] = std::make_unique<Map_CS>(protocol);
    serializers[INTERACT] = std::make_unique<Interact_CS>(protocol);
    serializers[CHAT] = std::make_unique<Chat_CS>(protocol);
    serializers[SETTINGS] = std::make_unique<Settings_CS>(protocol);
    serializers[DECREASE_HP] = std::make_unique<DecreaseLife_CS>(protocol);

    deserializers[SESSION_ADMIN] = std::make_unique<SesionAdminResponse>(protocol);
    deserializers[MOVEMENT] = std::make_unique<MovementResponse>(protocol);
    deserializers[MAP] = std::make_unique<MapResponse>(protocol);
    deserializers[INTERACT] = std::make_unique<InteractResponse>(protocol);
    deserializers[CHAT] = std::make_unique<ChatResponse>(protocol);
    deserializers[SETTINGS] = std::make_unique<SettingsResponse>(protocol);
    deserializers[DECREASE_HP] = std::make_unique<DecreaseLifeResponse>(protocol);
    deserializers[SERVER_IMPULSE] = std::make_unique<ServerImpulseResponse>(protocol);
}

void ClientProtocol::send_operation(const OperationDTO& operation_dto) {
    protocol.send_uint8(operation_dto.domain);
    serializers.at(operation_dto.domain)->serialize(operation_dto);
}

ServerResponseDTO ClientProtocol::receive_operation_response() {
    uint8_t domain = protocol.receive_uint8();
    return deserializers.at(domain)->deserialize();
}

void ClientProtocol::shutdown() { protocol.shutdown(); }
