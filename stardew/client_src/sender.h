#ifndef SENDER_H
#define SENDER_H

#include <cstdint>
#include "../common_src/dtos.h"
#include "../common_src/queue.h"
#include "../common_src/thread.h"

#include "client_protocol.h"

class Sender: public Thread {
private:
    ClientProtocol& protocol;
    Queue<CommandDTO>& to_send;
    Queue<uint8_t>& pending_ops;

public:
    Sender(ClientProtocol& protocol, Queue<CommandDTO>& to_send, Queue<uint8_t>& pending_ops);

    void run() override;

    ~Sender() override = default;
};

#endif
