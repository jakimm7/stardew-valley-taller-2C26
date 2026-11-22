#include "server_receiver.h"

#include <iostream>
#include <stdexcept>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_error.h"

ServerReceiver::ServerReceiver(ServerProtocol& protocol, GamesManager& games,
                               Queue<ServerResponseDTO>& outgoing, uint16_t client_id):
        protocol(protocol),
        outgoing(outgoing),
        handler(games, outgoing),
        client_id(client_id) {}

void ServerReceiver::run() {
    try {
        while (should_keep_running() && handler.handle(protocol.receive_operation())) {}
    } catch (const ConnectionClosed&) {
        // El cliente se fue (o cerramos nosotros): salida normal.
    } catch (const ClosedQueue&){
        // Desconexión por mala conectividad
    } catch (const ProtocolError& e) {
        std::cerr << "Cliente " << client_id << " desconectado: " << e.what() << "\n";
    } catch (const std::exception& e) {
        if (should_keep_running())
            std::cerr << "ServerReceiver (cliente " << client_id << "): " << e.what() << "\n";
    }
    // Desconexion sin pasar por el boton de salir (lo sacamos de la partida).
    handler.disconnect();

    try {
        outgoing.close();
    } catch (const std::runtime_error&) {
        // Ya la habia cerrado ClientHandler::kill
    }
}
