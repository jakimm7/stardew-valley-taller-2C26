#include "client_protocol.h"

#include <utility>

#include <sys/socket.h>

ClientProtocol::ClientProtocol(Socket&& skt): Protocol(std::move(skt)) {}

void ClientProtocol::send_join_game(const CommandDTO& dto) {
    send_uint8(OP_JOIN_GAME);
    send_uint8(dto.gameID);
}

void ClientProtocol::send_create_game(const CommandDTO& dto) {
    send_uint8(OP_CREATE_GAME);
    send_uint8(dto.required_players);
    send_uint8(dto.gameID);
}

uint8_t ClientProtocol::receive_return_code() { return receive_uint8(); }

void ClientProtocol::kill() {
    skt.shutdown(2);
    skt.close();
}
