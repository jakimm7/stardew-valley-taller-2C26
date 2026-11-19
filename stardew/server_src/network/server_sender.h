#ifndef SERVER_SENDER_H
#define SERVER_SENDER_H

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/thread.h"

#include "server_protocol.h"


class ServerSender: public Thread {
private:
    ServerProtocol& protocol;
    Queue<ServerResponseDTO>& exit_queue;

    void send_message_handler(const ServerResponseDTO& operation_dto);

public:
    ServerSender(ServerProtocol& protocol, Queue<ServerResponseDTO>& exit_queue);

    ServerSender(const ServerSender&) = delete;
    ServerSender& operator=(const ServerSender&) = delete;

    void run() override;

    ~ServerSender() override = default;
};

#endif