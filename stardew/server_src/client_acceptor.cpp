#include "client_acceptor.h"

#include <exception>
#include <utility>
#include <iostream>

#include <sys/socket.h>

#include "../common_src/liberror.h"

ClientAcceptor::ClientAcceptor(const std::string& port, GamesMonitor& monitor):
        acceptor(port.c_str()), monitor(monitor), keep_talking(true) {}

void ClientAcceptor::reap() {
    clients.remove_if([](auto* client) {
        bool is_dead = client->is_dead();
        if (is_dead) {
            client->join();
            delete client;
        }
        return is_dead;
    });
}

void ClientAcceptor::clear() {
    for (auto* client: clients) {
        client->kill();
        client->join();
        delete client;
    }
    clients.clear();
}

void ClientAcceptor::run() {
    try {
        while (keep_talking) {
            Socket peer = acceptor.accept();
            ClientHandler* client = new ClientHandler(std::move(peer), monitor);
            reap();
            clients.push_back(client);
            client->start();
        }
    } catch (const LibError& e) {
        if (keep_talking)
            std::cerr << "Client disconnected: " << e.what() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Unexpected exception: " << e.what() << "\n";
    }

    clear();
}

void ClientAcceptor::kill() {
    keep_talking = false;
    acceptor.shutdown(2);
    acceptor.close();
}

ClientAcceptor::~ClientAcceptor() { clear(); }
