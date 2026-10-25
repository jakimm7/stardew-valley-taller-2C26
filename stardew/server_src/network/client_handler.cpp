#include "client_handler.h"

#include <utility>

ClientHandler::ClientHandler(Socket&& peer, GamesManager& games_manager)
    : protocol(std::move(peer)),
      sender(protocol, sender_queue),
      receiver(protocol, sender_queue, games_manager) {}

void ClientHandler::start() {
    receiver.start();
    sender.start();
}

bool ClientHandler::is_dead() const {
    return !receiver.is_alive() && !sender.is_alive();
}

void ClientHandler::kill() {
    receiver.stop();
    sender.stop();
    protocol.shutdown();
}

void ClientHandler::join() {
    receiver.join();
    sender.join();
}
