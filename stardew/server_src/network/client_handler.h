#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/socket.h"
#include "../game_session/games_manager.h"
#include "server_protocol.h"
#include "server_receiver.h"
#include "server_sender.h"

class ClientHandler {
private:
    ServerProtocol protocol;
    Queue<ServerResponseDTO> sender_queue;
    ServerSender sender;
    ServerReceiver receiver;

public:
    ClientHandler(Socket&& peer, GamesManager& games_manager);

    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;

    void start();
    bool is_dead() const;
    void kill();
    void join();
};

#endif
