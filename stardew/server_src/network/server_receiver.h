#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/thread.h"
#include "../game_session/games_manager.h"

#include "receiver_handler.h"
#include "server_protocol.h"

// Hilo que recibe los mensajes de un cliente y se los pasa al ReceiverHandler.
// Cuando el cliente se desconecta, le avisa al handler para que lo saque de la partida
// y cierra la cola de salida para que el sender tambien termine.
class ServerReceiver: public Thread {
private:
    ServerProtocol& protocol;
    Queue<ServerResponseDTO>& responses_queue;
    ReceiverHandler handler;
    const uint16_t client_id;

public:
    ServerReceiver(ServerProtocol& protocol, GamesManager& games,
                   Queue<ServerResponseDTO>& responses_queue, uint16_t client_id);

    ServerReceiver(const ServerReceiver&) = delete;
    ServerReceiver& operator=(const ServerReceiver&) = delete;

    void run() override;

    ~ServerReceiver() override = default;
};

#endif
