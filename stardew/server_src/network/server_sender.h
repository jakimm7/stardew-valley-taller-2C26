#ifndef SERVER_SENDER_H
#define SERVER_SENDER_H

#include <cstdint>

#include "../../common_src/thread.h"
#include "../../common_src/queue.h"
#include "server_protocol.h"

class ServerSender: public Thread {
private:
    ServerProtocol& protocol_server;
    Queue<ServerResponseDTO>& exit_queue;
public:
    ServerSender(ServerProtocol& protocol_server, Queue<ServerResponseDTO>& exit_queue);

    ServerSender(const ServerSender&) = delete;
    ServerSender& operator=(const ServerSender&) = delete;

    void run() override;

    ~ServerSender() override = default;
};

#endif