#include "world_state_receiver.h"

WorldStateReceiver::WorldStateReceiver(ProtocolSdl& protocol,
                                       GameState& game_state)
    : protocol(protocol), game_state(game_state) {}

WorldStateReceiver::~WorldStateReceiver() {
  stop();
  join();
}

void WorldStateReceiver::run() {
  while (should_keep_running()) {
    auto world = protocol.receive_world_state();
    if (!world.has_value()) {
      break;
    }
    game_state.update_world(*world);
  }
}

void WorldStateReceiver::stop() {
  stop();
  try {
    protocol.shutdown();
  } catch (const std::exception&) {
  }
}
