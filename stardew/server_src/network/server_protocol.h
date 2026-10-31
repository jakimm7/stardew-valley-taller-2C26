#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include <cstdint>
#include <memory>
#include <unordered_map>

#include "../../common_src/dtos.h"
#include "../../common_src/protocol.h"
#include "../../common_src/socket.h"

#include "server_deserializer.h"
#include "server_serializer.h"

class ServerProtocol {
private:
    Protocol protocol;
    ServerSerializer serializer;
    std::unordered_map<uint8_t, std::unique_ptr<ServerDeserializer>> deserializers;
    std::unordered_map<uint8_t, std::unique_ptr<ServerSerializer>> serializers;

public:
    explicit ServerProtocol(Socket&& socket);

    ServerProtocol(const ServerProtocol&) = delete;
    ServerProtocol& operator=(const ServerProtocol&) = delete;

    OperationDTO receive_operation();
    void send_response(const ServerResponseDTO& response);

    void shutdown();
};

#endif
