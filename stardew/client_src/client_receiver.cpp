#include "client_receiver.h"
#include <stdexcept>

ClientReceiver::ClientReceiver(ClientProtocol& protocol_client, Queue<ServerResponseDTO>& entry_queue): entry_queue(entry_queue), protocol_client(protocol_client){}

void ClientReceiver::run() {
    try {
        while (true) {
            ServerResponseDTO server_response_dto = entry_queue.pop();
            protocol_client.send_operation(server_response_dto);
        }
    } catch (const ClosedQueue&) {
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
    }
}