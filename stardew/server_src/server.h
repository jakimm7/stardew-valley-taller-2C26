#ifndef SERVER_H
#define SERVER_H

#include <string>

#include "config/game_config.h"
#include "game_session/games_manager.h"
#include "network/acceptor.h"

class Server {
private:
    GameConfig config;
    GamesManager games_manager;
    Acceptor acceptor;

public:
    Server(const char* port, const std::string& config_path);
    void run();
};

#endif
