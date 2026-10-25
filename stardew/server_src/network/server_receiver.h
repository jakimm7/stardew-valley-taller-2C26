#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>
#include <string>

#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../../common_src/thread.h"
#include "../game_session/game_session.h"
#include "../game_session/games_manager.h"
#include "server_protocol.h"

class ServerReceiver : public Thread {
private:
    ServerProtocol& protocol;
    Queue<ServerResponseDTO>& sender_queue;
    GamesManager& games_manager;
    GameSession* session;
    uint16_t player_id;
    std::string lobby_player_name;
    bool client_exited;

    void handle_lobby(const OperationDTO& operation);
    void handle_in_game(const OperationDTO& operation);
    void handle_settings(const OperationDTO& operation);
    void list_games(const OperationDTO& operation);
    void create_game(const OperationDTO& operation);
    void join_game(const OperationDTO& operation);
    void load_game(const OperationDTO& operation);
    void enter_game(GameSession& target, const std::string& player_name, uint8_t action);
    void leave_game();
    void send_session_error(uint8_t action, const std::string& message);
    void send_settings_response(uint8_t action, uint8_t sub_action);

public:
    ServerReceiver(ServerProtocol& protocol, Queue<ServerResponseDTO>& sender_queue,
                   GamesManager& games_manager);
    void run() override;
};

#endif
