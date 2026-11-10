#ifndef RECEIVER_HANDLER_H
#define RECEIVER_HANDLER_H

#include <cstdint>
#include <functional>
#include <unordered_map>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../game_session/game_session.h"
#include "../game_session/games_manager.h"
#include "../game_session/lobby_handler.h"

// Decide que hacer con cada mensaje que llega de un cliente.
// Si esta en el lobby, se lo pasa al LobbyHandler.
// Si esta en partida, responde lo que es de la conexion y lo demas va a la cola de la sesion.
// Lo usa solo el receiver de esa conexion, desde su hilo.
class ReceiverHandler {
private:
    using SettingsHandler = std::function<void(const OperationDTO&)>;

    GamesManager& games;

    Queue<ServerResponseDTO>& responses_queue;  // esto lo lee el sender
    LobbyHandler lobby;

    GameSession* session;  // nullptr quiere decir que el cliente esta en el lobby
    uint16_t player_id;    // se asigna en GameSession

    // Acciones de SETTINGS que resuelve la conexion, sin pasar por la partida.
    std::unordered_map<uint8_t, SettingsHandler> settings_actions;

    void handle_game_message(OperationDTO operation);
    void enable_multiplayer();
    void send_settings_response(uint8_t action, uint8_t sub_action);
    void leave_game();

public:
    ReceiverHandler(GamesManager& games, Queue<ServerResponseDTO>& responses_queue);

    ReceiverHandler(const ReceiverHandler&) = delete;
    ReceiverHandler& operator=(const ReceiverHandler&) = delete;

    // Procesa un mensaje. Devuelve false cuando el cliente se va desde el lobby.
    bool handle(OperationDTO operation);

    // Lo saca de la partida si se desconecto sin pasar por el boton de salir.
    void disconnect();
};

#endif
