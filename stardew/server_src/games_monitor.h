#ifndef GAMES_MONITOR_H
#define GAMES_MONITOR_H

#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "../common_src/dtos.h"

#include "game.h"

class GamesMonitor {
private:
    std::map<std::string, Game> games;
    std::mutex mutex;

public:
    GamesMonitor();

    uint8_t create_game(const std::string& game_name, uint8_t required_players, uint8_t pet);
    uint8_t join_game(const std::string& game_name, uint8_t pet);
    ~GamesMonitor() = default;
};

#endif
