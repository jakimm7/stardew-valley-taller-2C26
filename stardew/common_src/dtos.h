#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>

constexpr uint8_t SUCCESS = 0;
constexpr uint8_t FAILURE = 1;

constexpr uint8_t OP_JOIN_GAME = 1;
constexpr uint8_t OP_CREATE_GAME = 2;

struct GameInfo {
    std::string game_name;
    uint8_t current_players;
    uint8_t required_players;

    GameInfo(const std::string& name, uint8_t current, uint8_t required):
        game_name(name), current_players(current), required_players(required) {}
};

struct CommandDTO {
    const uint8_t operation;
    const uint8_t gameID;
    const uint8_t required_players;

    // unirse
    CommandDTO(uint8_t gameID):
        operation(OP_JOIN_GAME), required_players(0), gameID(gameID) {}

    //crear
    CommandDTO(uint8_t req, uint8_t gameID):
            operation(OP_CREATE_GAME), required_players(req), gameID(gameID) {}
};

struct OperationDTO {
    uint8_t operation;
    std::string game_name;
    std::string player_name;

    // iniciar partida
    OperationDTO(uint8_t operation, std::string game_name, std::string player_name):
        operation(operation), game_name(game_name), player_name(player_name) {}
};

#endif
