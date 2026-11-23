#include "client_receiver.h"

#include <iostream>
#include <stdexcept>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

ClientReceiver::ClientReceiver(ClientProtocol& protocol_client, Queue<ServerResponseDTO>& incoming):
        incoming(incoming), protocol_client(protocol_client) {}

void ClientReceiver::run() {
    try {
        while (should_keep_running()) {
            const ServerResponseDTO response = protocol_client.receive_operation_response();
            incoming.push(response);
            if (response.domain == SETTINGS && response.action == EXIT_GAME)
                break;  // vuelve al lobby con la misma conexion: lo que sigue lo lee el lobby
        }
    } catch (const ConnectionClosed& e) {
    } catch (const ProtocolError& e) {
        std::cerr << "Desconectado del servidor: " << e.what() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
    }
    try {
        incoming.close();
    } catch (const std::runtime_error&) {}
}
