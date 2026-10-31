#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <cstdint>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../game_session/games_manager.h"

#include "server_protocol.h"
#include "server_receiver.h"
#include "server_sender.h"

// Es dueño del protocolo, de la cola de salida y de los dos hilos (sender y receiver.
class ClientHandler {
private:
    ServerProtocol protocol;
    Queue<ServerResponseDTO> exit_queue;
    ServerSender sender;
    ServerReceiver receiver;
    bool started;
    bool killed;

public:
    ClientHandler(Socket&& socket, GamesManager& games, uint16_t client_id);

    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;
    ClientHandler(ClientHandler&&) = delete;
    ClientHandler& operator=(ClientHandler&&) = delete;

    void start();
    void kill();
    bool is_dead() const;

    ~ClientHandler();
};

#endif