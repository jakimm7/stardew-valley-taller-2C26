#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include <cstdint>
#include <utility>
#include <vector>
#include <map>
#include <functional>

#include "../common_src/dtos.h"
#include "../common_src/protocol.h"
#include "../common_src/socket.h"

class ServerProtocol: public Protocol {
private:
    std::map<uint8_t, std::function<void()>> commandDispatcher;

    

    OperationDTO set_domain();
public:
    // Server Protocol public constructor
    explicit ServerProtocol(Socket&& skt);

    oper receive_operation();
    CommandDTO receive_join_game();
    CommandDTO receive_create_game();
    void send_return_code(uint8_t ret);
    void kill();


    ServerProtocol(ServerProtocol&&) = default;
    ServerProtocol& operator=(ServerProtocol&&) = default;

    ~ServerProtocol() override = default;
};

#endif
