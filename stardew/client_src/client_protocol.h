#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <cstdint>
#include <memory>

#include "../common_src/protocol.h"
#include "../common_src/dtos.h"
#include "client_serializer.h"
#include "client_deserializer.h"

class ClientProtocol {
private:
    Protocol protocol;
    std::unique_ptr<ClientSerializer> build_serializer(uint8_t domain);
    std::unique_ptr<ClientDeserializer> build_deserializer(uint8_t domain);
public:
    explicit ClientProtocol(Socket&& socket);

    void send_operation(const OperationDTO& operation_dto);

    ServerResponseDTO receive_operation_response();
};

#endif
