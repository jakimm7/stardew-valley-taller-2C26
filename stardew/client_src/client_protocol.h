#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <cstdint>
#include <memory>

#include "../common_src/protocol.h"
#include "../common_src/dtos.h"
#include "client_serializer.h"

class ClientProtocol {
private:
    Protocol protocol;
    std::unique_ptr<Serializer> build_serializer(uint8_t domain);
public:
    explicit ClientProtocol(Socket&& socket);

    void send_operation(const OperationDTO& operation_dto);

    OperationDTO receive_operation_response();
};

#endif
