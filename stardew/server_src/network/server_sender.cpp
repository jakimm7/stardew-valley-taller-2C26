#include "server_sender.h"

#include <iostream>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_error.h"

ServerSender::ServerSender(ServerProtocol& protocol, Queue<ServerResponseDTO>& outgoing):
        protocol(protocol), outgoing(outgoing) {}

void ServerSender::run() {
    try {
        while (should_keep_running()) {
            send_message_handler(outgoing.pop());
        }
    } catch (const ClosedQueue&) {
        protocol.shutdown();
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