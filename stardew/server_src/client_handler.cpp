#include "client_handler.h"

#include <iostream>
#include <utility>
#include <vector>

#include "../common_src/connection_closed.h"
#include "../common_src/dtos.h"
#include "../common_src/liberror.h"


ClientHandler::ClientHandler(Socket&& skt, GamesMonitor& monitor):
        protocol(std::move(skt)), monitor(monitor), keep_talking(true), finished(false) {}

void ClientHandler::run() {
    try {
        while (keep_talking) {
            uint8_t operation = protocol.receive_operation();
            if (operation == OP_JOIN_GAME) {
                CommandDTO cmd = protocol.receive_join_game();
                uint8_t ret = monitor.join_game(cmd.game_name, cmd.pet);

                if (ret == SUCCESS)
                    protocol.send_return_code(SUCCESS);
                else
                    protocol.send_return_code(FAILURE);

            } else if (operation == OP_LIST_GAMES) {
                std::vector<GameInfo> games = monitor.get_games();
                protocol.send_games_list(games);
            } else if (operation == OP_CREATE_GAME) {
                CommandDTO cmd = protocol.receive_create_game();
                uint8_t ret = monitor.create_game(cmd.game_name, cmd.required_players, cmd.pet);

                if (ret == SUCCESS)
                    protocol.send_return_code(SUCCESS);
                else
                    protocol.send_return_code(FAILURE);
            }
        }
    } catch (const ConnectionClosed&) {  // el cliente cerró la conexión, no es un error
    } catch (const LibError& e) {
        std::cerr << "Client disconnected: " << e.what() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Unexpected exception: " << e.what() << "\n";
    }
    finished = true;
    keep_talking = false;
}

void ClientHandler::kill() {
    keep_talking = false;
    protocol.kill();
}

bool ClientHandler::is_dead() const { return finished; }
