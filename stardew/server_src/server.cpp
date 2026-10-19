#include "server.h"

#include <iostream>
#include <utility>
Server::Server(const std::string& port): monitor(), acceptor(port, monitor) {}


void Server::run() {
    acceptor.start();

    char c;

    while (std::cin.get(c)) {
        if (c == 'q')
            break;
    }

    acceptor.kill();
    acceptor.join();
}
