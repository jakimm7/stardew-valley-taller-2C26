#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include "day_config.h"
#include "enemies_config.h"
#include "player_config.h"
#include "prices_config.h"
#include "server_config.h"

struct GameConfig {
    ServerConfig server;
    PlayerConfig player;
    DayConfig day;
    PricesConfig prices;
    EnemiesConfig enemies;
};

#endif
