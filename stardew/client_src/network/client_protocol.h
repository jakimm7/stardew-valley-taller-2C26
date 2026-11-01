#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <cstdint>
#include <memory>
#include <unordered_map>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol.h"
#include "../../common_src/socket.h"

#include "client_deserializer.h"
#include "../client_serializer.h"

class ClientProtocol {
private:
    Protocol protocol;
    std::unordered_map<uint8_t, std::unique_ptr<ClientSerializer>> serializers;
    std::unordered_map<uint8_t, std::unique_ptr<ClientDeserializer>> deserializers;

public:
    explicit ClientProtocol(Socket&& socket);

    ClientProtocol(const ClientProtocol&) = delete;
    ClientProtocol& operator=(const ClientProtocol&) = delete;

    void send_operation(const OperationDTO& operation_dto);
    ServerResponseDTO receive_operation_response();
    void shutdown();
};

#endif
