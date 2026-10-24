#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <cstdint>
#include "../common_src/protocol.h"
#include "../common_src/dtos.h"

class ClientProtocol {
private:
    Protocol protocol;
    Serializer build_serializer(uint8_t domain);
public:
    explicit ClientProtocol(Socket&& socket);

    void send_operation(const OperationDTO& operation_dto);
};

#endif
