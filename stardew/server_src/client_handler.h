#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <atomic>
#include <memory>

#include "../common_src/protocol.h"
#include "../common_src/queue.h"
#include "../common_src/thread.h"
#include "game_monitor.h"
#include "sender.h"

// --- Hilo Principal: Recibe de la red y avisa al monitor ---
class ClientHandler : public Thread {
 private:
  Protocol protocol;
  GameMonitor& game_monitor;
  uint16_t id;

  std::shared_ptr<Queue<std::vector<EntityDTO>>> queue;
  Sender sender;
  std::atomic<bool> is_alive;

 public:
  ClientHandler(Protocol&& protocol, GameMonitor& monitor);
  ~ClientHandler() override;

  bool is_dead() const;
  void stop() override;

 protected:
  void run() override;
};

#endif
