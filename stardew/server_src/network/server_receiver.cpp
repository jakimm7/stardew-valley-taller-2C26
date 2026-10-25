#include "server_receiver.h"

#include <iostream>
#include <utility>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

ServerReceiver::ServerReceiver(ServerProtocol& protocol, GamesManager& games,
                               Queue<ServerResponseDTO>& responses_queue, uint16_t client_id):
        protocol(protocol), games(games), responses_queue(responses_queue), client_id(client_id) {}

void ServerReceiver::run() {
    try {
        while (should_keep_running()) {
            handle(protocol.receive_operation_response());
        }
    } catch (const ConnectionClosed&) {
        // El cliente se fue (o cerramos nosotros): salida normal.
    } catch (const std::exception& e) {
        if (should_keep_running())
            std::cerr << "ServerReceiver (cliente " << client_id << "): " << e.what() << "\n";
    }
    // notify_disconnection();
}

void ServerReceiver::handle(OperationDTO operation) {
    if (session == nullptr)
        // MAL
    else
        // MAL
}

// FALTA JUNTAR CON LO DEL LOBBY