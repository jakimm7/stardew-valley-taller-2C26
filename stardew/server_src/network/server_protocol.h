#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include <cstdint>
#include <memory>

#include "../../common_src/protocol.h"
#include "../../common_src/dtos.h"
#include "server_deserializer.h"
#include "server_serializer.h"

class ServerProtocol {
private:
    Protocol protocol;
    std::unique_ptr<ServerSerializer> build_serializer(uint8_t domain);
    std::unique_ptr<ServerDeserializer> build_deserializer(uint8_t domain);
public:
    explicit ServerProtocol(Socket&& socket);

    void send_operation(const ServerResponseDTO& server_response_dto);

    OperationDTO receive_operation_response();

    void shutdown();
};

#endif
