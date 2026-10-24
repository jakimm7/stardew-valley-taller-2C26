#include "client_protocol.h"

#include <utility>
#include <stdexcept>

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

// USAR MAP (Despues lo haces)
std::unique_ptr<ClientSerializer> ClientProtocol::build_serializer(uint8_t domain) {
    switch (domain) {
        case SESSION_ADMIN:
            return std::make_unique<SessionAdmin_CS>(protocol);
        case MOVEMENT:
            return std::make_unique<Movement_CS>(protocol);
        case MAP:
            return std::make_unique<Map_CS>(protocol);
        case INTERACT:
            return std::make_unique<Interact_CS>(protocol);
        case CHAT:
            return std::make_unique<Chat_CS>(protocol);
        case SETTINGS:
            return std::make_unique<Settings_CS>(protocol);
        default:
            throw std::runtime_error("Dominio inválido");
    }
}

std::unique_ptr<ClientDeserializer> ClientProtocol::build_deserializer(uint8_t domain) {
    switch (domain) {
    case SESSION_ADMIN:
        return std::make_unique<SessionAdmin_CD>(protocol);
    case MOVEMENT:
        return std::make_unique<Movement_CD>(protocol);
    case MAP:
        return std::make_unique<Map_CD>(protocol);
    case INTERACT:
        return std::make_unique<Interact_CD>(protocol);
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

ServerResponseDTO ClientProtocol::receive_operation_response() {
    uint8_t domain = protocol.receive_uint8();
    std::unique_ptr<ClientDeserializer> deserializer = build_deserializer(domain);
    return deserializer->deserialize();
}
