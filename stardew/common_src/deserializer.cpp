#include "deserializer.h"
#include <utility>
#include <stdexcept>
#include "protocol_constants.h"

using namespace Protocol_constants;

OperationDTO Deserializer::build_2_bytes_dto(uint8_t domain, uint8_t action) {
    uint16_t val16 = protocol.receive_uint16();
    return OperationDTO(domain, action, val16);
}

Deserializer::Deserializer(Socket&& socket): protocol(std::move(socket)) {}

OperationDTO Deserializer::deserialize() {
    uint8_t accion_id = protocol.receive_uint8();
    return actionDispatcher.at(accion_id)(); // .at() lanza excepción limpia si llega un byte inválido
}

SesionAdmin::SesionAdmin(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[LIST_MAPS] = [this]() {
        return OperationDTO(SESION_ADMIN, LIST_MAPS);
    };

    actionDispatcher[CREATE_GAME] = [this]() {
        std::string game_name = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        uint8_t map_id = protocol.receive_uint8();
        return OperationDTO(SESION_ADMIN, CREATE_GAME, std::move(game_name), std::move(player_name), map_id);
    };

    actionDispatcher[JOIN_GAME] = [this]() {
        std::string join_code = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        return OperationDTO(SESION_ADMIN, JOIN_GAME, std::move(join_code), std::move(player_name));
    };

    for (uint8_t action : {LIST_MAPS, LOAD_GAME}) {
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
    actionDispatcher[CHEST] = [this]() {
        uint8_t sub_action = protocol.receive_uint8();
        uint16_t object_id = protocol.receive_uint16();
        uint16_t chest_id = protocol.receive_uint16();
        uint8_t moved_quantity = protocol.receive_uint8();
        return OperationDTO(INTERACT, CHEST, sub_action, object_id, chest_id, moved_quantity);
    };

    for (uint8_t entity : {PLAYER, CROP}) {
        actionDispatcher[entity] = [this, entity]() {
            uint8_t sub_action = protocol.receive_uint8();
            uint16_t target_id = protocol.receive_uint16();
            return OperationDTO(INTERACT, entity, sub_action, target_id);
        };
    }

    actionDispatcher[PARCEL] = [this]() {
        uint8_t sub_action = protocol.receive_uint8();
        uint16_t parcel_id = protocol.receive_uint16();
        switch (sub_action) {
        case CULTIVATE:{
            uint8_t seed_id = protocol.receive_uint8();
            return OperationDTO(INTERACT, PARCEL, sub_action, parcel_id, seed_id);
        }
        case TILL:
            return OperationDTO(INTERACT, PARCEL, sub_action, parcel_id);
        default:
            throw std::runtime_error("Acción para interactuar con parcela invalida");
        }
    };

    actionDispatcher[INVENTORY] = [this]() {
        uint8_t sub_action = protocol.receive_uint8();
        uint16_t object_id = protocol.receive_uint16();
        switch (sub_action) {
        case OBJECT:
            return OperationDTO(INTERACT, INVENTORY, sub_action, object_id);
        case FURNITURE: {
            uint16_t pos_x = protocol.receive_uint16();
            uint16_t pos_y = protocol.receive_uint16();
            return OperationDTO(INTERACT, INVENTORY, sub_action, object_id, pos_x, pos_y);
        }
        default:
            throw std::runtime_error("Objeto para interactuar invalido");
        }
    };

    for (uint8_t entity : {MERCHANT, MONSTER, COW, MINE}) { // tema bed
        actionDispatcher[entity] = [this, entity]() {
            return build_2_bytes_dto(INTERACT, entity);
        };
    }

    actionDispatcher[BED] = [this]() {
        return OperationDTO(INTERACT, BED);
    };
}

Chat::Chat(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[MERCHANT_CHAT] = [this]() {
        uint16_t merchant_id = protocol.receive_uint16();
        std::string message = protocol.receive_string();
        return OperationDTO(CHAT, MERCHANT_CHAT, merchant_id, std::move(message));
    };

    actionDispatcher[PLAYER_CHAT] = [this]() {
        uint8_t chat_mode = protocol.receive_uint8();
        std::string message = protocol.receive_string();
        switch (chat_mode) {
        case PRIVATE_CHAT: {
            uint16_t player_id = protocol.receive_uint16();
            return OperationDTO(CHAT, PLAYER_CHAT, PRIVATE_CHAT, player_id, std::move(message));
        }
        case CHEAT:
            return OperationDTO(CHAT, PLAYER_CHAT, CHEAT, NONE_ID, std::move(message));
        case PUBLIC_CHAT:
            return OperationDTO(CHAT, PLAYER_CHAT, PUBLIC_CHAT, NONE_ID, std::move(message));
        default:
            throw std::runtime_error("Modo de chat invalido");
        }
    };
}

Settings::Settings(Socket&& socket): Deserializer(std::move(socket)) {
    for (uint8_t action : {SOUND_CONTROL, MUSIC_CONTROL}) {
        actionDispatcher[action] = [this, action]() {
            uint8_t sub_action = protocol.receive_uint8();
            return OperationDTO(SETTINGS, action, sub_action);
        };
    }
    for (uint8_t action : {MULTIPLAYER, EXIT_GAME}) {
        actionDispatcher[action] = [this, action]() {
            return OperationDTO(SETTINGS, action);
        };
    }
}