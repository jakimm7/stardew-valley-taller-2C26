#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>

constexpr uint8_t SUCCESS = 0;
constexpr uint8_t FAILURE = 1;

constexpr uint8_t OP_JOIN_GAME = 1;
constexpr uint8_t OP_LIST_GAMES = 2;
constexpr uint8_t OP_CREATE_GAME = 3;

constexpr uint8_t PET_NONE = 0;
constexpr uint8_t PET_CAT = 1;
constexpr uint8_t PET_DOG = 2;

struct GameInfo {
    std::string game_name;
    uint8_t current_players;
    uint8_t required_players;

    GameInfo(const std::string& name, uint8_t current, uint8_t required):
        game_name(name), current_players(current), required_players(required) {}
};

struct CommandDTO {
    const uint8_t operation;
    const uint8_t pet;
    const uint8_t required_players;
    const std::string game_name;

    // unirse
    CommandDTO(uint8_t pet, const std::string& name):
        operation(OP_JOIN_GAME), pet(pet), required_players(0), game_name(name) {}

    //crear
    CommandDTO(uint8_t pet, uint8_t req, const std::string& name):
            operation(OP_CREATE_GAME), pet(pet), required_players(req), game_name(name) {}
    // listar
    CommandDTO(): operation(OP_LIST_GAMES), pet(0), required_players(0), game_name() {}
};

#endif
