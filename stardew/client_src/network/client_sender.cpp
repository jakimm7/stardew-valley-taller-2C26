#include "client_sender.h"

#include <iostream>
#include <stdexcept>

#include "../../common_src/connection_closed.h"
#include "../../common_src/protocol_error.h"

ClientSender::ClientSender(ClientProtocol& protocol_client, Queue<OperationDTO>& exit_queue):
        protocol_client(protocol_client), exit_queue(exit_queue) {}

void ClientSender::run() {
    try {
        while (should_keep_running()) {
            send_message_handler(exit_queue.pop());
        }
    } catch (const ClosedQueue&) {
    } catch (const ConnectionClosed&) {
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
    }
}

void ClientSender::send_message_handler(const OperationDTO& operation_dto) {
    try {
        protocol_client.send_operation(operation_dto);
    } catch (const ProtocolError& e) {
        std::cerr << "Discarted message: " << e.what() << "\n";
    }
}