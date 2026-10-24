#ifndef THREAD_ACCEPTOR_H
#define THREAD_ACCEPTOR_H

#include <atomic>
#include <list>
#include <memory>
#include <mutex>
#include <string>

#include "../common_src/socket.h"
#include "../common_src/thread.h"
#include "client_handler.h"
#include "game_monitor.h"

class ThreadAcceptor : public Thread {
 private:
  Socket& listener;
  GameMonitor& game_monitor;
  std::list<std::shared_ptr<ClientHandler>> clients;
  std::mutex clients_mutex;
  std::atomic<bool> stopped;

  void reap_dead_clients();
  void stop_all_clients();

 public:
  ThreadAcceptor(Socket& socket, GameMonitor& monitor);
  ~ThreadAcceptor() override;

  void run() override;
  void stop() override;
};

#endif
