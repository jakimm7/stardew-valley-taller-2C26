#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <atomic>

#include "../common_src/thread.h"

#include "games_monitor.h"
#include "server_protocol.h"

class ClientHandler: public Thread {
private:
    ServerProtocol protocol;
    GamesMonitor& monitor;

    std::atomic_bool keep_talking;
    std::atomic_bool finished;

public:
    ClientHandler(Socket&& skt, GamesMonitor& monitor);

    void run() override;
    void kill();
    bool is_dead() const;
    ~ClientHandler() override = default;
};

#endif
