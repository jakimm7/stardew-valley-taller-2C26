#include "server_protocol.h"

#include <string>
#include <utility>

#include <arpa/inet.h>
#include <sys/socket.h>

ServerProtocol::ServerProtocol(Socket&& skt): Protocol(std::move(skt)) {}

uint8_t ServerProtocol::receive_operation() { return receive_uint8(); }

CommandDTO ServerProtocol::receive_join_game() {
    uint8_t gameID = receive_uint8();

    return CommandDTO(gameID);
}

CommandDTO ServerProtocol::receive_create_game() {
    uint8_t required_players = receive_uint8();
    uint8_t gameID = receive_string();

    return CommandDTO(required_players, gameID);
}

void ServerProtocol::send_return_code(uint8_t ret) { send_uint8(ret); }

void ServerProtocol::kill() {
    try {
        skt.shutdown(2);
    } catch (const std::exception&) {
        // no lanzo mensaje de excepción porque significaría
        // simplemente que el cliente ya se fue, no un error.
    }
    skt.close();
}
