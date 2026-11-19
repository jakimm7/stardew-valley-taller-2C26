#include "client_handler.h"

#include <utility>

namespace {
constexpr unsigned int MAX_QUEUE_REQUESTS = 1000;
}

ClientHandler::ClientHandler(Socket&& socket, GamesManager& games, uint16_t client_id):
        protocol(std::move(socket)),
        exit_queue(MAX_QUEUE_REQUESTS),
        sender(protocol, exit_queue),
        receiver(protocol, games, exit_queue, client_id),
        started(false),
        killed(false) {}

void ClientHandler::start() {
    sender.start();
    receiver.start();
    started = true;
}

void ClientHandler::kill() {
    if (killed)
        return;
    killed = true;

    sender.stop();
    receiver.stop();

    try {
        exit_queue.close();
    } catch (const std::exception&) {
        // La cola ya estaba cerrada, no hay que hacer nada, la excepción "muere" aca
    }

    // Aca apagamos el socket por si el receiver estaba colgado esperando mensajes del protocolo
    try {
        protocol.shutdown();
    } catch (const std::exception&) {
        // El socket ya se había cerrado, el cliente ya se habia ido
    }

    // joineo
    if (started) {
        sender.join();
        receiver.join();
    }
}

bool ClientHandler::is_dead() const { return !receiver.is_alive(); }

ClientHandler::~ClientHandler() {
    try {
        kill();
    } catch (...) {}
}