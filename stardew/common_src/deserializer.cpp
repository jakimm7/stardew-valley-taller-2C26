#include "deserializer.h"
#include <utility>

constexpr uint8_t SESION_ADMIN = 0;
constexpr uint8_t CREATE_GAME = 0;
constexpr uint8_t JOIN_GAME = 1;
constexpr uint8_t LOAD_GAME = 2;

constexpr uint8_t MOVEMENT = 1;
constexpr uint8_t UP = 0;
constexpr uint8_t DOWN = 1;
constexpr uint8_t RIGHT = 2;
constexpr uint8_t LEFT = 3;

constexpr uint8_t MAP = 2;
constexpr uint8_t FARM = 0;
constexpr uint8_t COMMUNITY_CENTER = 1;
constexpr uint8_t MARKET = 2;
constexpr uint8_t CAVE = 3;
constexpr uint8_t HOME = 4;

constexpr uint8_t INTERACT = 3;
constexpr uint8_t PLAYER = 0;
constexpr uint8_t ACCEPT_GIFT = 0;
constexpr uint8_t GIFT = 1;
constexpr uint8_t CHEST = 1;
constexpr uint8_t OPEN = 0;
constexpr uint8_t SAVE = 1;
constexpr uint8_t TAKE = 2;
constexpr uint8_t MERCHANT = 2;
constexpr uint8_t MONSTER = 3;
constexpr uint8_t CROP = 4; // CULTIVO
constexpr uint8_t WATER = 0;
constexpr uint8_t REAP = 1;
constexpr uint8_t INVENTORY = 6;
constexpr uint8_t OBJECT = 0;
constexpr uint8_t FURNITURE = 1;
constexpr uint8_t PARCEL = 5;
constexpr uint8_t COW = 7;

Deserializer::Deserializer(Socket&& socket): protocol(std::move(socket)) {}

OperationDTO Deserializer::serialize() {
    uint8_t accion_id = protocol.receive_uint8();
    return actionDispatcher[accion_id]();
}

SesionAdmin::SesionAdmin(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[CREATE_GAME] = [this]()
    {
        std::string gamen_name = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        return OperationDTO(SESION_ADMIN, CREATE_GAME, gamen_name, player_name);
    };
    actionDispatcher[JOIN_GAME] = [this]()
    {
        uint16_t game_id = protocol.receive_uint16();
        return OperationDTO(JoinLoadGame{}, SESION_ADMIN, JOIN_GAME, game_id);
    };
    actionDispatcher[LOAD_GAME] = [this]()
    {
        uint16_t game_id = protocol.receive_uint16();
        return OperationDTO(JoinLoadGame{}, SESION_ADMIN, LOAD_GAME, game_id);
    };
}

Movement::Movement(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[UP] = [this]()
    {
        return OperationDTO(TerrainMove{}, MOVEMENT,UP);
    };
    actionDispatcher[DOWN] = [this]()
    {
        return OperationDTO(TerrainMove{}, MOVEMENT,DOWN);
    };
    actionDispatcher[RIGHT] = [this]()
    {
        return OperationDTO(TerrainMove{}, MOVEMENT,RIGHT);
    };
    actionDispatcher[LEFT] = [this]()
    {
        return OperationDTO(TerrainMove{}, MOVEMENT,LEFT);
    };
}

Map::Map(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[FARM] = [this]()
    {
        return OperationDTO(MapMove{}, MAP, FARM);
    };
    actionDispatcher[COMMUNITY_CENTER] = [this]()
    {
        return OperationDTO(MapMove{}, MAP, COMMUNITY_CENTER);
    };
    actionDispatcher[MARKET] = [this]()
    {
        return OperationDTO(MapMove{}, MAP, MARKET);
    };
    actionDispatcher[CAVE] = [this]()
    {
        return OperationDTO(MapMove{}, MAP, CAVE);
    };
    actionDispatcher[HOME] = [this]()
    {
        return OperationDTO(MapMove{}, MAP, HOME);
    };
}

// Interact::Interact(Socket&& socket): Deserializer(std::move(socket)) {
//     actionDispatcher[PLAYER] = [this]()
//     {
//         uint8_t action_id = protocol.receive_uint8();
//         uint16_t player_id = protocol.receive_uint16();
//         return
//     };
// }
