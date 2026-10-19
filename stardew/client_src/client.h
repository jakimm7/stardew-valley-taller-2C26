#ifndef CLIENT_H
#define CLIENT_H

#include <string>

#include "../common_src/dtos.h"
#include "../common_src/queue.h"

#include "client_protocol.h"
#include "parser.h"
#include "receiver.h"
#include "sender.h"


class Client {
private:
    ClientProtocol protocol;
    Queue<CommandDTO> to_send;
    Queue<uint8_t> pending_ops;
    Sender sender;
    Receiver receiver;
    Parser parser;

public:
    Client(const std::string& hostname, const std::string& servicename)
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    void run();

    ~Client() = default;
};

#endif

