#include "sender.h"

#include "../common_src/protocol_constants.h"

Sender::Sender(Protocol& protocol,
               std::shared_ptr<Queue<std::vector<EntityDTO>>> queue)
    : protocol(protocol), queue(std::move(queue)) {}

void Sender::run() {
  try {
    while (should_keep_running()) {
      std::vector<EntityDTO> snapshot = queue->pop();

      protocol.send_uint8(Protocol_constants::MAP);
      protocol.send_uint8(Protocol_constants::UPDATE_WORLD);
      protocol.send_uint16(static_cast<uint16_t>(snapshot.size()));

      for (const auto& entity : snapshot) {
        protocol.send_uint16(static_cast<uint16_t>(entity.id));
        protocol.send_uint16(entity.x);
        protocol.send_uint16(entity.y);
        protocol.send_uint8(entity.facing_left ? 1 : 0);
      }
    }
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
  }
}

void Sender::stop() {
  stop();
  queue->close();
}
