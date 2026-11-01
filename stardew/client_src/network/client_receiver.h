#ifndef CLIENT_RECEIVER_H
#define CLIENT_RECEIVER_H

#include <cstdint>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/thread.h"

#include "client_protocol.h"

class ClientReceiver: public Thread {
private:
    Queue<ServerResponseDTO>& entry_queue;
    ClientProtocol& protocol_client;

public:
    ClientReceiver(ClientProtocol& protocol_client, Queue<ServerResponseDTO>& entry_queue);

    void run() override;

    ~ClientReceiver() override = default;
};

#endif
