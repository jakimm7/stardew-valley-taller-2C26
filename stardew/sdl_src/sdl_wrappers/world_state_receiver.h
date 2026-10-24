#ifndef WORLD_STATE_RECEIVER_H
#define WORLD_STATE_RECEIVER_H

#include <atomic>

#include "../../client_src/protocol_sdl.h"
#include "../../common_src/thread.h"
#include "game_state.h"

class WorldStateReceiver : public Thread {
 private:
  ProtocolSdl& protocol;
  GameState& game_state;

 protected:
  void run() override;

 public:
  WorldStateReceiver(ProtocolSdl& protocol, GameState& game_state);
  ~WorldStateReceiver() override;

  void stop() override;
};

#endif
