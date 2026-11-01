#include "../client_sender.h"

#include <iostream>
#include <stdexcept>

#include "../../common_src/connection_closed.h"

ClientSender::ClientSender(ClientProtocol& protocol_client, Queue<OperationDTO>& exit_queue):
        protocol_client(protocol_client), exit_queue(exit_queue) {}

void ClientSender::run() {
    try {
        while (should_keep_running()) {
            OperationDTO operation_dto = exit_queue.pop();
            protocol_client.send_operation(operation_dto);
        }
    } catch (const ClosedQueue&) {
    } catch (const ConnectionClosed&) {
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
    }
}