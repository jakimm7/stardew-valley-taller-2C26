#include "client_protocol.h"

#include <utility>
#include <stdexcept>

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

// USAR MAP (Despues lo haces)
std::unique_ptr<ClientSerializer> ClientProtocol::build_serializer(uint8_t domain) {
    switch (domain) {
        case SESSION_ADMIN:
            return std::make_unique<SessionAdmin_S>(protocol);
        case MOVEMENT:
            return std::make_unique<Movement_S>(protocol);
        case MAP:
            return std::make_unique<Map_S>(protocol);
        case INTERACT:
            return std::make_unique<Interact_S>(protocol);
        case CHAT:
            return std::make_unique<Chat_S>(protocol);
        case SETTINGS:
            return std::make_unique<Settings_S>(protocol);
        default:
            throw std::runtime_error("Dominio inválido");
    }
}

std::unique_ptr<ClientDeserializer> ClientProtocol::build_deserializer(uint8_t domain) {
    switch (domain) {
    case SESSION_ADMIN:
        return std::make_unique<SessionAdmin_D>(protocol);
    case MOVEMENT:
        return std::make_unique<Movement_D>(protocol);
    case MAP:
        return std::make_unique<Map_D>(protocol);
    case INTERACT:
        return std::make_unique<Interact_D>(protocol);
    case CHAT:
        return std::make_unique<Chat_D>(protocol);
    case SETTINGS:
        return std::make_unique<Settings_D>(protocol);
    default:
        throw std::runtime_error("Dominio inválido");
    }
}

ClientProtocol::ClientProtocol(Socket&& socket): protocol(std::move(socket)) {}

void ClientProtocol::send_operation(const OperationDTO& operation_dto) {
    protocol.send_uint8(operation_dto.domain);
    std::unique_ptr<ClientSerializer> serializer = build_serializer(operation_dto.domain);
    serializer->serialize(operation_dto);
}

OperationDTO ClientProtocol::receive_operation_response() {
    uint8_t domain = protocol.receive_uint8();
    std::unique_ptr<ClientDeserializer> deserializer = build_deserializer(domain);
    return deserializer->deserialize();
}
