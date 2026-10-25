#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>
#include <string>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/thread.h"
#include "../game_session/games_manager.h"
#include "server_protocol.h"

class ServerReceiver: public Thread {
private:
    ServerProtocol& protocol;
    GamesManager& games;
    Queue<ServerResponseDTO>& responses_queue;  // buzon de este cliente (lo lee el sender)
    const uint16_t client_id;                   // id de la conexion, solo para los logs

    GameSession* session = nullptr;             // partida actual; nullptr = lobby
    uint16_t player_id = 0;                     // lo asigna la GameSession al entrar
    std::string player_name;                    // el ultimo nombre que mando el cliente

    void handle(OperationDTO operation);

public:
    ServerReceiver(ServerProtocol& protocol, GamesManager& games,
                   Queue<ServerResponseDTO>& responses_queue, uint16_t client_id);

    ServerReceiver(const ServerReceiver&) = delete;
    ServerReceiver& operator=(const ServerReceiver&) = delete;

    void run() override;

    ~ServerReceiver() override = default;
};

#endif