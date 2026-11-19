#ifndef CLIENT_SENDER_H
#define CLIENT_SENDER_H

#include <cstdint>

#include "../../common_src/queue.h"
#include "../../common_src/thread.h"

#include "client_protocol.h"

class ClientSender: public Thread {
private:
    ClientProtocol& protocol_client;
    Queue<OperationDTO>& exit_queue;

    void send_message_handler(const OperationDTO& operation_dto);

public:
    ClientSender(ClientProtocol& protocol_client, Queue<OperationDTO>& exit_queue);

    void run() override;

    ~ClientSender() override = default;
};

#endif