#ifndef SERVER_H
#define SERVER_H

#include <atomic>
#include <string>

#include "../common_src/socket.h"
#include "../common_src/thread.h"
#include "game_monitor.h"
#include "thread_acceptor.h"

class Server : public Thread {
 private:
  Socket socket;
  ThreadAcceptor acceptor;
  GameMonitor game_monitor;

 public:
  Server(const std::string service);

  void run() override;
  void stop() override;

  ~Server() override;
};

#endif
