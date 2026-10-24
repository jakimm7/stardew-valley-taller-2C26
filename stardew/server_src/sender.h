#ifndef SENDER_H
#define SENDER_H

#include <atomic>
#include <memory>
#include <vector>

#include "../common_src/dtos.h"
#include "../common_src/protocol.h"
#include "../common_src/queue.h"
#include "../common_src/thread.h"

class Sender : public Thread {
 private:
  Protocol& protocol;
  std::shared_ptr<Queue<std::vector<EntityDTO>>> queue;

 public:
  Sender(Protocol& protocol,
         std::shared_ptr<Queue<std::vector<EntityDTO>>> queue);

  void run() override;
  void stop() override;
};

#endif
