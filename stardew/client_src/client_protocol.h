#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <string>
#include <vector>

#include "../common_src/dtos.h"
#include "../common_src/protocol.h"
#include "../common_src/socket.h"

class ClientProtocol: public Protocol {
public:
    explicit ClientProtocol(Socket&& skt);

    void send_join_game(const CommandDTO& dto);
    void send_create_game(const CommandDTO& dto);
    uint8_t receive_return_code();
    void kill();

    ~ClientProtocol() override = default;
};
#endif
