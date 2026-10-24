#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include "../../common_src/player_operation.h"
#include "../../common_src/thread.h"
#include "../../common_src/queue.h"
#include "clients_manager.h"
#include "game_world.h"
#include "game_config.h"

class GameLoop : public Thread {
private:
    Queue<PlayerOperation>& command_queue;
    ClientsManager& clients_manager;
    GameWorld world;
    int ticks_per_second;

    void process_pending_commands();
    void handle_operation(const PlayerOperation& operation);
    void update_game_state(int ticks_to_advance);
    void broadcast_state();

public:
    GameLoop(Queue<PlayerOperation>& queue, ClientsManager& monitor, const GameConfig& cfg);
    void run() override;
};

#endif