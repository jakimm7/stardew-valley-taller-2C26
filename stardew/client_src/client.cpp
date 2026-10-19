#include "client.h"

#include <exception>
#include <iostream>

#define END_OF_PETITION "fin"

Client::Client(const std::string& hostname, const std::string& servicename):
        protocol(Socket(hostname.c_str(), servicename.c_str())),
        to_send(),
        pending_ops(),
        sender(protocol, to_send, pending_ops),
        receiver(protocol, pending_ops) {}

void Client::run() {
    sender.start();
    receiver.start();

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == END_OF_PETITION)
            break;
        try {
            CommandDTO cmd = parser.parse_command(line);
            to_send.push(cmd);
        } catch (const std::exception& e) {
            std::cerr << "Unexpected error: " << e.what() << "\n";
            break;
        }
    }

    to_send.close();
    sender.join();
    receiver.join();
}
