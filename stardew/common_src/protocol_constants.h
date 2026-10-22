#ifndef STARDEW_PROTOCOL_CONSTANTS_H
#define STARDEW_PROTOCOL_CONSTANTS_H
#include <stdint.h>

namespace Protocol_constants {
    // Dominios
    constexpr uint8_t SESION_ADMIN = 0;
    constexpr uint8_t MOVEMENT = 1;
    constexpr uint8_t MAP = 2;
    constexpr uint8_t INTERACT = 3;

    // Acciones del Lobby
    constexpr uint8_t CREATE_GAME = 0;
    constexpr uint8_t JOIN_GAME = 1;
    constexpr uint8_t LOAD_GAME = 2;

    // Acciones de MOVEMENT -> SDL
    constexpr uint8_t UP = 0;
    constexpr uint8_t DOWN = 1;
    constexpr uint8_t RIGHT = 2;
    constexpr uint8_t LEFT = 3;

    // Acciones de MAP
    constexpr uint8_t FARM = 0;
    constexpr uint8_t COMMUNITY_CENTER = 1;
    constexpr uint8_t MARKET = 2;
    constexpr uint8_t CAVE = 3;
    constexpr uint8_t HOME = 4;
    constexpr uint8_t UPDATE_WORLD = 5;

    // Acciones de INTERACT
    constexpr uint8_t PLAYER = 0;
    constexpr uint8_t CHEST = 1;
    constexpr uint8_t MERCHANT = 2;
    constexpr uint8_t MONSTER = 3;
    constexpr uint8_t CROP = 4;
    constexpr uint8_t PARCEL = 5;
    constexpr uint8_t INVENTORY = 6;
    constexpr uint8_t COW = 7;
}  // namespace Protocol_constants

#endif  // STARDEW_PROTOCOL_CONSTANTS_H