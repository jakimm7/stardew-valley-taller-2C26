#ifndef RECEIVER_H
#define RECEIVER_H

#include <vector>

#include "../common_src/dtos.h"
#include "../common_src/queue.h"
#include "../common_src/thread.h"

#include "client_protocol.h"
#include "printer.h"

class Receiver: public Thread {
private:
    ClientProtocol& protocol;
    Queue<uint8_t>& pending_ops;
    Printer printer;

public:
    Receiver(ClientProtocol& protocol, Queue<uint8_t>& pending_ops);
    void run() override;
    ~Receiver() override = default;
};
#endif
