#include "client_protocol.h"

#include <utility>
#include <stdexcept>

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

// USAR MAP (Despues lo haces)
std::unique_ptr<Serializer> ClientProtocol::build_serializer(uint8_t domain) {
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

ClientProtocol::ClientProtocol(Socket&& socket): protocol(std::move(socket)) {}

void ClientProtocol::send_operation(const OperationDTO& operation_dto) {
    protocol.send_uint8(operation_dto.domain);
    std::unique_ptr<Serializer> serializer = build_serializer(operation_dto.domain);
    serializer->serialize(operation_dto);
}

OperationDTO ClientProtocol::receive_operation_response() {
    uint8_t domain = protocol.receive_uint8();
    std::unique_ptr<
}
