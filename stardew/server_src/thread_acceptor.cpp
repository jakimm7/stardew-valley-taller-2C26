#include "thread_acceptor.h"

#include <iostream>
#include <utility>

ThreadAcceptor::ThreadAcceptor(Socket& socket, GameMonitor& monitor)
    : listener(socket), game_monitor(monitor), stopped(false) {}

ThreadAcceptor::~ThreadAcceptor() {
  this->stop();
  this->join();
}

void ThreadAcceptor::reap_dead_clients() {
  std::lock_guard<std::mutex> lock(clients_mutex);
  clients.remove_if([](const std::shared_ptr<ClientHandler>& client) {
    if (client->is_dead()) {
      client->join();
      return true;
    }
    return false;
  });
}

void ThreadAcceptor::stop_all_clients() {
  std::lock_guard<std::mutex> lock(clients_mutex);
  for (auto& client : clients) {
    client->stop();
  }
  for (auto& client : clients) {
    client->join();
  }
  clients.clear();
}

void ThreadAcceptor::run() {
  try {
    while (should_keep_running()) {
      Socket peer = listener.accept();
      if (!should_keep_running()) break;

      reap_dead_clients();

      auto protocol = Protocol(std::move(peer));
      auto client =
          std::make_shared<ClientHandler>(std::move(protocol), game_monitor);

      {
        std::lock_guard<std::mutex> lock(clients_mutex);
        clients.push_back(client);
      }
      client->start();
    }
  } catch (const std::exception& e) {
    if (should_keep_running()) {
      std::cerr << e.what() << "\n";
    }
  }
}

void ThreadAcceptor::stop() {
  bool expected = false;
  if (!stopped.compare_exchange_strong(expected, true)) return;

  Thread::stop();
  try {
    listener.shutdown(2);
    listener.close();
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
  }

  stop_all_clients();
}
