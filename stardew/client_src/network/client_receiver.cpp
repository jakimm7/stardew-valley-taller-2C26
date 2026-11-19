#include "client_receiver.h"

#include <iostream>
#include <stdexcept>
#include <utility>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_error.h"

ClientReceiver::ClientReceiver(ClientProtocol& protocol_client,
                               Queue<ServerResponseDTO>& entry_queue):
        entry_queue(entry_queue), protocol_client(protocol_client) {}

void ClientReceiver::run() {
    try {
        while (should_keep_running()) {
            ServerResponseDTO server_response_dto = protocol_client.receive_operation_response();
            entry_queue.push(std::move(server_response_dto));
        }
    } catch (const ConnectionClosed& e) {
    } catch (const ProtocolError& e) {
        std::cerr << "Desconectado del servidor: " << e.what() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
    }
    try {
        entry_queue.close();
    } catch (const std::runtime_error&) {}
}