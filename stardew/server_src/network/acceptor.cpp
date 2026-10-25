#include "acceptor.h"

#include <iostream>
#include <utility>

#include <sys/socket.h>

#include "../../common_src/liberror.h"

Acceptor::Acceptor(const char* port, GamesManager& games_manager)
    : skt(port), games_manager(games_manager) {}

void Acceptor::run() {
    try {
        while (should_keep_running()) {
            Socket peer = skt.accept();
            auto client = std::make_unique<ClientHandler>(std::move(peer), games_manager);
            client->start();
            clients.push_back(std::move(client));
            reap_dead();
        }
    } catch (const LibError& e) {
        if (should_keep_running())
            std::cerr << "Acceptor: " << e.what() << "\n";
    }
    kill_all();
}

void Acceptor::stop() {
    Thread::stop();
    try {
        skt.shutdown(SHUT_RDWR);
    } catch (const LibError&) {
    }
    skt.close();
}

void Acceptor::reap_dead() {
    clients.remove_if([](const std::unique_ptr<ClientHandler>& client) {
        if (!client->is_dead())
            return false;
        client->join();
        return true;
    });
}

void Acceptor::kill_all() {
    for (auto& client : clients)
        client->kill();
    for (auto& client : clients)
        client->join();
    clients.clear();
}
