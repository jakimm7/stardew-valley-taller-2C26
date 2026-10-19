#include "server_protocol.h"

#include <string>
#include <utility>

#include <arpa/inet.h>
#include <sys/socket.h>

ServerProtocol::ServerProtocol(Socket&& skt): Protocol(std::move(skt)) {}

uint8_t ServerProtocol::receive_operation() { return receive_uint8(); }

CommandDTO ServerProtocol::receive_join_game() {
    uint8_t pet = receive_uint8();
    std::string game_name = receive_string();

    return CommandDTO(pet, std::move(game_name));
}

CommandDTO ServerProtocol::receive_create_game() {
    uint8_t pet = receive_uint8();
    uint8_t required_players = receive_uint8();
    std::string game_name = receive_string();

    return CommandDTO(pet, required_players, std::move(game_name));
}

//esta me la paso claudio
void ServerProtocol::send_games_list(const std::vector<GameInfo>& games) {
    std::vector<uint8_t> payload;

    uint16_t cantidad = htons(games.size());
    payload.insert(payload.end(), reinterpret_cast<uint8_t*>(&cantidad),
                   reinterpret_cast<uint8_t*>(&cantidad) + sizeof(cantidad));

    for (const auto& game: games) {
        payload.push_back(game.current_players);
        payload.push_back(game.required_players);

        uint16_t largo = htons(game.game_name.size());
        payload.insert(payload.end(), reinterpret_cast<uint8_t*>(&largo),
                       reinterpret_cast<uint8_t*>(&largo) + sizeof(largo));

        payload.insert(payload.end(), game.game_name.begin(), game.game_name.end());
    }

    if (skt.sendall(payload.data(), payload.size()) != static_cast<int>(payload.size()))
        throw ConnectionClosed();
}

void ServerProtocol::send_return_code(uint8_t ret) { send_uint8(ret); }

void ServerProtocol::kill() {
    try {
        skt.shutdown(SHUT_RDWR);
    } catch (const std::exception&) {
        // no lanzo mensaje de excepción porque significaría
        // simplemente que el cliente ya se fue, no un error.
    }
    skt.close();
}
