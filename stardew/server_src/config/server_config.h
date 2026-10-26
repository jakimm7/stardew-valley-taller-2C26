#ifndef SERVER_CONFIG_H
#define SERVER_CONFIG_H

#include <cstdint>
#include <string>
#include <vector>

struct ServerConfig {
    int ticks_per_second;
    uint8_t max_players;
    std::vector<std::string> maps;
};

#endif
