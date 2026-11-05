#include "server_receiver.h"

#include <iostream>

#include "../../common_src/connection_closed.h"

ServerReceiver::ServerReceiver(ServerProtocol& protocol, GamesManager& games,
                               Queue<ServerResponseDTO>& responses_queue, uint16_t client_id):
        protocol(protocol), handler(games, responses_queue), client_id(client_id) {}

void ServerReceiver::run() {
    try {
        while (should_keep_running() && handler.handle(protocol.receive_operation())) {}
    } catch (const ConnectionClosed&) {
        // El cliente se fue (o cerramos nosotros): salida normal.
    } catch (const std::exception& e) {
        if (should_keep_running())
            std::cerr << "ServerReceiver (cliente " << client_id << "): " << e.what() << "\n";
    }
    // Desconexion sin pasar por el boton de salir (lo sacamos de la partida).
    handler.disconnect();
}
