#ifndef ACCEPTOR_H
#define ACCEPTOR_H

#include <cstdint>
#include <list>
#include <memory>

#include "../../common_src/socket.h"
#include "../../common_src/thread.h"
#include "../game_session/games_manager.h"
#include "client_handler.h"

class Acceptor : public Thread {
private:
    Socket skt;
    GamesManager& games_manager;
    std::list<std::unique_ptr<ClientHandler>> clients;
    uint16_t next_client_id;

    void reap_dead();
    void kill_all();

public:
    Acceptor(const char* port, GamesManager& games_manager);
    void run() override;
    void stop() override;
};

#endif
