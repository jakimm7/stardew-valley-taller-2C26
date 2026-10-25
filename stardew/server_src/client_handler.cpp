#include "client_handler.h"
#include "server_sender.h"
#include "network/server_receiver.h"

ClientHandler::ClientHandler(Socket&& socket, GamesManager& games_monitor, uint16_t player_id) :
        protocol(std::move(socket)), exit_queue(), sender(protocol, exit_queue),
        receiver(protocol, games_monitor, exit_queue, player_id), started(false), killed(false) { }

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
        // ya estaba cerrada: no hay nada que hacer
    }

    try {
        protocol.shutdown();
    } catch (const std::exception&) {
        // el cliente ya se había ido: el shutdown puede fallar y no importa
    }

    if (started) {
        sender.join();
        receiver.join();
    }
}

bool ClientHandler::is_dead() const { return !receiver.is_alive(); }

ClientHandler::~ClientHandler() {
    try {
        kill();
    } catch (...) {
    }
}
