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
constexpr uint8_t CHEST = 1;
constexpr uint8_t MERCHANT = 2;
constexpr uint8_t MONSTER = 3;
constexpr uint8_t CROP = 4; // CULTIVO
constexpr uint8_t PARCEL = 5;
constexpr uint8_t INVENTORY = 6;
constexpr uint8_t COW = 7;

OperationDTO Deserializer::build_3_bytes_dto(uint8_t domain, uint8_t action) {
    uint8_t val8 = protocol.receive_uint8();
    uint16_t val16 = protocol.receive_uint16();
    return OperationDTO(domain, action, val8, val16);
}

OperationDTO Deserializer::build_2_bytes_dto(uint8_t domain, uint8_t action) {
    uint16_t val16 = protocol.receive_uint16();
    return OperationDTO(domain, action, val16);
}

Deserializer::Deserializer(Socket&& socket): protocol(std::move(socket)) {}

OperationDTO Deserializer::deserialize() {
    uint8_t accion_id = protocol.receive_uint8();
    return actionDispatcher[accion_id]();
}

SesionAdmin::SesionAdmin(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[CREATE_GAME] = [this]() {
        std::string game_name = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        return OperationDTO(SESION_ADMIN, CREATE_GAME, game_name, player_name);
    };

    for (uint8_t action : {JOIN_GAME, LOAD_GAME}) {
        actionDispatcher[action] = [this, action]() {
            return build_2_bytes_dto(SESION_ADMIN, action);
        };
    }
}

Movement::Movement(Socket&& socket): Deserializer(std::move(socket)) {
    for (uint8_t dir : {UP, DOWN, RIGHT, LEFT}) {
        actionDispatcher[dir] = [dir]() {
            return OperationDTO(MOVEMENT, dir);
        };
    }
}

Map::Map(Socket&& socket): Deserializer(std::move(socket)) {
    for (uint8_t place : {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        actionDispatcher[place] = [place]() {
            return OperationDTO(MAP, place);
        };
    }
}

Interact::Interact(Socket&& socket): Deserializer(std::move(socket)) {
    for (uint8_t entity : {PLAYER, CHEST, CROP, PARCEL, INVENTORY}) {
        actionDispatcher[entity] = [this, entity]() {
            return build_3_bytes_dto(INTERACT, entity);
        };
    }

    for (uint8_t entity : {MERCHANT, MONSTER, COW}) {
        actionDispatcher[entity] = [this, entity]() {
            return build_2_bytes_dto(INTERACT, entity);
        };
    }
}