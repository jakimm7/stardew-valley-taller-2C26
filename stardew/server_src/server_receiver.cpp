#include "server_receiver.h"

#include <iostream>
#include <utility>

#include "../common_src/connection_closed.h"
#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

ServerReceiver::ServerReceiver(ServerProtocol& protocol, GamesManager& monitor, Queue<PlayerOperation>& exit_queue, uint16_t player_id):
        protocol(protocol), monitor(monitor), exit_queue(exit_queue), player_id(player_id) {}

void ServerReceiver::run() {
    try {
        while (should_keep_running()) {
            handle(protocol.receive_operation_response());
        }
    } catch (const ConnectionClosed&) {
    } catch (const std::exception& e) {
        if (should_keep_running())
            std::cerr << "ServerReceiver (jugador " << player_id << "): " << e.what() << "\n";
    }
    notify_disconnection(); // ATENCION CON ESTO!
}

void ServerReceiver::handle(OperationDTO operation) {
    if (match_queue == nullptr) {
        match_queue = monitor.handle_session(player_id, operation, outgoing);
        return;
    }
    exit_queue->push(PlayerOperation{.player_id = player_id, .dto = std::move(operation)});
}

void ServerReceiver::notify_disconnection() {
    if (exit_queue == nullptr)
        return;
    try {
        exit_queue.push(PlayerOperation{
                .player_id = player_id, .dto = OperationDTO{.domain = SETTINGS, .action = EXIT_GAME}});
    } catch (const ClosedQueue&) {
        // La partida ya termino: no hace falta avisar.
    }
}