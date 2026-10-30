#include <atomic>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"

class InputHandler {
 private:
  Queue<OperationDTO>& outgoing_queue;
  std::atomic<bool>& is_running;

 public:
  InputHandler(Queue<OperationDTO>& queue, std::atomic<bool>& running_flag);
  void poll_events();
};
