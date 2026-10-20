#include "server_protocol.h"
#include "../common_src/serealizer.h"

#include <string>
#include <utility>
#include <memory>

#include <arpa/inet.h>
#include <sys/socket.h>

#define GESTION_SESION 0
#define MOVIMIENTO 1
#define MAPA 2
#define INTERACTUAR 3
#define CHAT 4
#define CONFIGURACION 5

OperationDTO ServerProtocol::set_domain() {
    uint8_t operation_domain = receive_uint8();

}

ServerProtocol::ServerProtocol(Socket&& skt): Protocol(std::move(skt)) {
    commandDispatcher[GESTION_SESION] = [this]()
    {
        return std::make_unique<GestionSesion>();
    };
    commandDispatcher[MOVIMIENTO] = [this]()
    {
        return std::make_unique<Movimiento>();
    };
    commandDispatcher[MAPA] = [this]()
    {
        return std::make_unique<Mapa>();
    };
    commandDispatcher[INTERACTUAR] = [this]()
    {
        return std::make_unique<Interactuar>();
    };
    commandDispatcher[CHAT] = [this]()
    {
        return std::make_unique<Chat>();
    };
    commandDispatcher[CONFIGURACION] = [this]()
    {
        return std::make_unique<Configuracion>();
    };
}

uint8_t ServerProtocol::receive_operation() { return receive_uint8(); }

CommandDTO ServerProtocol::receive_join_game() {
    uint8_t gameID = receive_uint8();

    return CommandDTO(gameID);
}

CommandDTO ServerProtocol::receive_create_game() {
    uint8_t required_players = receive_uint8();
    uint8_t gameID = receive_uint8();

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
