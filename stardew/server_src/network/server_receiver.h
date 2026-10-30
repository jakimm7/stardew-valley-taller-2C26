#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/thread.h"
#include "../game_session/games_manager.h"
#include "../game_session/lobby_handler.h"

#include "server_protocol.h"

// Cuando esta en el lobby, le manda cada mensaje al LobbyHandler
// Cuando esta en partida, le manda cada mensaje a la cola de la sesion
// Cuando se va de la partida con boton o desconexion lo saca automaticamente
class ServerReceiver: public Thread {
private:
    ServerProtocol& protocol;
    Queue<ServerResponseDTO>& responses_queue;  // esto lo lee el sender
    const uint16_t client_id;
    LobbyHandler lobby;

    GameSession*
            session;  // la inicializamos en nullptr, quiere decir que el cliente esta en el lobby
    uint16_t player_id;  // se asigna en gamesession

    void handle(OperationDTO operation);
    void handle_game_message(OperationDTO operation);
    void enable_multiplayer();
    void send_settings_response(uint8_t action, uint8_t sub_action);
    void leave_game();

public:
    ServerReceiver(ServerProtocol& protocol, GamesManager& games,
                   Queue<ServerResponseDTO>& responses_queue, uint16_t client_id);

    ServerReceiver(const ServerReceiver&) = delete;
    ServerReceiver& operator=(const ServerReceiver&) = delete;

    void run() override;

    ~ServerReceiver() override = default;
};

#endif