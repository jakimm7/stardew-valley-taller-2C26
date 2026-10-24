#include "server.h"

#include <chrono>
#include <iostream>
#include <thread>

Server::Server(const std::string service)
    : socket(service.c_str()), acceptor(socket, game_monitor) {}

void Server::run() {
  if (!should_keep_running()) return;

  acceptor.start();

  char c;
  while (std::cin >> c) {
    if (c == 'q') {
      break;
    }
  }
}

Server::~Server() { stop(); }

void Server::stop() {
  Thread::stop();
  acceptor.stop();
  acceptor.join();
}
