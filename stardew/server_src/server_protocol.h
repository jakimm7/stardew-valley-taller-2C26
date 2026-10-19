#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include <cstdint>
#include <utility>
#include <vector>

#include "../common_src/dtos.h"
#include "../common_src/protocol.h"
#include "../common_src/socket.h"

class ServerProtocol: public Protocol {
public:
    explicit ServerProtocol(Socket&& skt);

    uint8_t receive_operation();
    CommandDTO receive_join_game();
    CommandDTO receive_create_game();
    void send_return_code(uint8_t ret);
    void send_games_list(const std::vector<GameInfo>& games);
    void kill();


    ServerProtocol(ServerProtocol&&) = default;
    ServerProtocol& operator=(ServerProtocol&&) = default;

    ~ServerProtocol() override = default;
};

#endif
