#include "server_protocol.h"

#include <utility>
#include <stdexcept>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

// USAR MAP (Despues lo haces)
// TENEMOS QUE MODIFICARLO
std::unique_ptr<ServerSerializer> ClientProtocol::build_serializer(uint8_t domain) {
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

std::unique_ptr<ServerDeserializer> ServerProtocol::build_deserializer(uint8_t domain) {
    switch (domain) {
    case SESSION_ADMIN:
        return std::make_unique<SessionAdmin_SD>(protocol);
    case MOVEMENT:
        return std::make_unique<Movement_SD>(protocol);
    case MAP:
        return std::make_unique<Map_SD>(protocol);
    case INTERACT:
        return std::make_unique<Interact_SD>(protocol);
    case CHAT:
        return std::make_unique<Chat_SD>(protocol);
    case SETTINGS:
        return std::make_unique<Settings_SD>(protocol);
    default:
        throw std::runtime_error("Dominio inválido");
    }
}

ServerProtocol::ServerProtocol(Socket&& socket): protocol(std::move(socket)) {}

void ServerProtocol::send_operation(const ServerResponseDTO& server_response_dto) {
    protocol.send_uint8(server_response_dto.domain);
    std::unique_ptr<ServerSerializer> serializer = build_serializer(server_response_dto.domain);
    serializer->serialize(server_response_dto);
}

OperationDTO ServerProtocol::receive_operation_response() {
    uint8_t domain = protocol.receive_uint8();
    std::unique_ptr<ServerDeserializer> deserializer = build_deserializer(domain);
    return deserializer->deserialize();
}

void ServerProtocol::shutdown() {
    protocol.shutdown();
}
