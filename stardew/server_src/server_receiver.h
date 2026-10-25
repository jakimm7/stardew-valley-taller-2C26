#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>

#include "../common_src/dtos.h"
#include "../common_src/player_operation.h"
#include "../common_src/queue.h"
#include "../common_src/thread.h"
#include "game_session/games_manager.h"
#include "server_protocol.h"

// Monitor completar despues
class ServerReceiver: public Thread {
private:
    ServerProtocol& protocol;
    GamesManager& monitor;
    Queue<PlayerOperation>& exit_queue;
    const uint16_t player_id;

    void handle(OperationDTO operation);
    void notify_disconnection();

public:
    ServerReceiver(ServerProtocol& protocol, GamesManager& monitor, Queue<PlayerOperation>& exit_queue, uint16_t player_id);

    ServerReceiver(const ServerReceiver&) = delete;
    ServerReceiver& operator=(const ServerReceiver&) = delete;

    void run() override;

    ~ServerReceiver() override = default;
};

#endif