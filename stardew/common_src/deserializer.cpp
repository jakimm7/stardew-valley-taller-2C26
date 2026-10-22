#include "deserializer.h"
#include <utility>
#include "protocol_constants.h"


// OperationDTO Deserializer::build_3_bytes_dto(uint8_t domain, uint8_t action) {
//     uint8_t val8 = protocol.receive_uint8();
//     uint16_t val16 = protocol.receive_uint16();
//     return OperationDTO(domain, action, val8, val16);
// }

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
    for (uint8_t action : {LIST_MAPS, LIST_GAMES}) {
        actionDispatcher[action] = [this, action]() {
            return build_2_bytes_dto(SESION_ADMIN, action);
        };
    }

    actionDispatcher[CREATE_GAME] = [this]() {
        std::string game_name = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        uint8_t map_id = protocol.receive_uint8();

        return OperationDTO(SESION_ADMIN, CREATE_GAME, game_name, player_name, map_id);
    };

    actionDispatcher[JOIN_GAME] = [this]() {
        std::string join_code = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        return OperationDTO(SESION_ADMIN, JOIN_GAME, join_code, player_name);
    };

    actionDispatcher[LOAD_GAME] = [this]() {
        uint16_t game_id = protocol.receive_uint16();
        return OperationDTO(SESION_ADMIN, LOAD_GAME, game_id);
    };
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
            uint8_t sub_action = protocol.receive_uint8();
            uint16_t target_id = protocol.receive_uint16();
            return OperationDTO(INTERACT, entity, sub_action, target_id);
        };
    }

    for (uint8_t entity : {MERCHANT, MONSTER, COW}) {
        actionDispatcher[entity] = [this, entity]() {
            return build_2_bytes_dto(INTERACT, entity);
        };
    }
}
