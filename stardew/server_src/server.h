#ifndef SERVER_H
#define SERVER_H

#include <string>

#include "../common_src/socket.h"

#include "client_acceptor.h"
#include "games_monitor.h"

class Server {
private:
    GamesMonitor monitor;
    ClientAcceptor acceptor;

public:
    explicit Server(const std::string& port);

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    void run();

    ~Server() = default;
};

#endif
