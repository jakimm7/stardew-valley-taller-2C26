#ifndef SERVER_SENDER_H
#define SERVER_SENDER_H

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/thread.h"
#include "server_protocol.h"

class ServerSender : public Thread {
private:
    ServerProtocol& protocol;
    Queue<ServerResponseDTO>& queue;

public:
    ServerSender(ServerProtocol& protocol, Queue<ServerResponseDTO>& queue);
    void run() override;
};

#endif
