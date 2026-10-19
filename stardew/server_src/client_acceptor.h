#ifndef CLIENT_ACCEPTOR_H
#define CLIENT_ACCEPTOR_H

#include <atomic>
#include <list>
#include <string>

#include "../common_src/socket.h"
#include "../common_src/thread.h"

#include "client_handler.h"
#include "games_monitor.h"

class ClientAcceptor: public Thread {
private:
    Socket acceptor;
    std::list<ClientHandler*> clients;
    GamesMonitor& monitor;
    std::atomic<bool> keep_talking;

    void reap();
    void clear();

public:
    ClientAcceptor(const std::string& port, GamesMonitor& monitor);

    void run() override;
    void kill();

    ~ClientAcceptor() override;
};

#endif
