#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <cstdint>

#include "network/server_protocol.h"
#include "server_receiver.h"
#include "network/server_sender.h"
#include "../common_src/queue.h"

class ClientHandler {
private:
    ServerProtocol protocol;
    Queue<ServerResponseDTO> exit_queue;
    ServerSender sender;
    ServerReceiver receiver;
    bool started;
    bool killed;
public:
    ClientHandler(ServerProtocol& protocol, GamesManager& monitor,
                       Queue<ServerResponseDTO>& exit_queue, uint16_t player_id);
    void start();
    void kill();
    bool is_dead() const;
    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;
    ClientHandler(ClientHandler&&) = delete;
    ClientHandler& operator=(ClientHandler&&) = delete;
    ~ClientHandler();
};

#endif
