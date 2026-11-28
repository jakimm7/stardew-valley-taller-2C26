#include "acceptor.h"

#include <iostream>
#include <utility>

#include <sys/socket.h>

#include "../../common_src/liberror.h"

Acceptor::Acceptor(const char* port, GamesManager& games_manager):
        skt(port), games_manager(games_manager), next_client_id(0) {}

void Acceptor::run() {
    try {
        while (should_keep_running()) {
            reap_dead();
            Socket peer = skt.accept();
            auto client = std::make_unique<ClientHandler>(std::move(peer), games_manager,
                                                          next_client_id++);
            client->start();
            clients.push_back(std::move(client));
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
    } catch (const LibError&) {}
    skt.close();
}

void Acceptor::reap_dead() {
    auto it = clients.begin();
    while (it != clients.end()) {
        if ((*it)->is_dead()) {
            it = clients.erase(it);
        } else {
            ++it;
        }
    }
}

void Acceptor::kill_all() {
    for (auto& client: clients) client->kill();
    clients.clear();
}
