#include "server_sender.h"

#include <iostream>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_error.h"

ServerSender::ServerSender(ServerProtocol& protocol, Queue<ServerResponseDTO>& exit_queue):
        protocol(protocol), exit_queue(exit_queue) {}

void ServerSender::run() {
    try {
        while (should_keep_running()) {
            protocol.send_response(exit_queue.pop());
        }
    } catch (const ClosedQueue&) {
        // El ClientHandler cerro la cola: el cliente se desconecta o el server cierra.
    } catch (const ConnectionClosed&) {
        // El cliente se fue mientras le mandabamos algo.
    } catch (const std::exception& e) {
        if (should_keep_running())
            std::cerr << "ServerSender: " << e.what() << "\n";
    }
}

void ServerSender::send_message_handler(const ServerResponseDTO& operation_dto) {
    try {
        protocol.send_response(operation_dto);
    } catch (const ProtocolError& e) {
        std::cerr << "Discarded message: " << e.what() << "\n";
    }
}