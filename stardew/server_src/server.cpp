#include "server.h"

#include <iostream>
#include <string>

namespace {
constexpr const char* QUIT_COMMAND = "q";
}

Server::Server(const char* port, const std::string& config_path)
    : config(GameConfig::load_from_file(config_path)),
      games_manager(config),
      acceptor(port, games_manager) {}

void Server::run() {
    acceptor.start();

    std::string line;
    while (std::getline(std::cin, line) && line != QUIT_COMMAND) {}

    acceptor.stop();
    acceptor.join();
    games_manager.stop_all();
}
