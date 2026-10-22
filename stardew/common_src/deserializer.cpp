#include "deserializer.h"
#include <utility>
#include <stdexcept>
#include "protocol_constants.h"

using namespace Protocol_constants;

OperationDTO Deserializer::build_2_bytes_dto(uint8_t domain, uint8_t action) {
    uint16_t val16 = protocol.receive_uint16();
    return OperationDTO{.domain = domain, .action = action, .target_id = val16};
}

Deserializer::Deserializer(Socket&& socket): protocol(std::move(socket)) {}

OperationDTO Deserializer::deserialize() {
    uint8_t accion_id = protocol.receive_uint8();
    return actionDispatcher.at(accion_id)(); // .at() lanza excepción limpia si llega un byte inválido
}

SesionAdmin::SesionAdmin(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[LIST_MAPS] = [this]() {
        return OperationDTO{.domain = SESION_ADMIN, .action = LIST_MAPS};
    };

    actionDispatcher[CREATE_GAME] = [this]() {
        std::string game_name = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        uint8_t map_id = protocol.receive_uint8();
        return OperationDTO{.domain = SESION_ADMIN,
                            .action = CREATE_GAME,
                            .map_id = map_id,
                            .game_name = std::move(game_name),
                            .player_name = std::move(player_name)};
    };

    actionDispatcher[JOIN_GAME] = [this]() {
        std::string join_code = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        return OperationDTO{.domain = SESION_ADMIN,
                            .action = JOIN_GAME,
                            .player_name = std::move(player_name),
                            .join_code = std::move(join_code)};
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
            return OperationDTO{.domain = MOVEMENT, .action = dir};
        };
    }
}

Map::Map(Socket&& socket): Deserializer(std::move(socket)) {
    for (uint8_t place : {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        actionDispatcher[place] = [place]() {
            return OperationDTO{.domain = MAP, .action = place};
        };
    }
}

Interact::Interact(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[CHEST] = [this]() {
        uint8_t sub_action = protocol.receive_uint8();
        uint16_t object_id = protocol.receive_uint16();
        uint16_t chest_id = protocol.receive_uint16();
        uint8_t moved_quantity = protocol.receive_uint8();
        return OperationDTO{.domain = INTERACT,
                            .action = CHEST,
                            .sub_action = sub_action,
                            .target_id = object_id,
                            .sub_target_id = chest_id,
                            .moved_quantity = moved_quantity};
    };

    for (uint8_t entity : {PLAYER, CROP}) {
        actionDispatcher[entity] = [this, entity]() {
            uint8_t sub_action = protocol.receive_uint8();
            uint16_t target_id = protocol.receive_uint16();
            return OperationDTO{.domain = INTERACT,
                                .action = entity,
                                .sub_action = sub_action,
                                .target_id = target_id};
        };
    }

    actionDispatcher[PARCEL] = [this]() {
        uint8_t sub_action = protocol.receive_uint8();
        uint16_t parcel_id = protocol.receive_uint16();
        switch (sub_action) {
        case CULTIVATE: {
            uint8_t seed_id = protocol.receive_uint8();
            return OperationDTO{.domain = INTERACT,
                                .action = PARCEL,
                                .sub_action = sub_action,
                                .target_id = parcel_id,
                                .sub_target_id = seed_id};
        }
        case TILL:
            return OperationDTO{.domain = INTERACT,
                                .action = PARCEL,
                                .sub_action = sub_action,
                                .target_id = parcel_id};
        default:
            throw std::runtime_error("Acción para interactuar con parcela invalida");
        }
    };

    actionDispatcher[INVENTORY] = [this]() {
        uint8_t sub_action = protocol.receive_uint8();
        uint16_t object_id = protocol.receive_uint16();
        switch (sub_action) {
        case OBJECT:
            return OperationDTO{.domain = INTERACT,
                                .action = INVENTORY,
                                .sub_action = sub_action,
                                .target_id = object_id};
        case FURNITURE: {
            uint16_t pos_x = protocol.receive_uint16();
            uint16_t pos_y = protocol.receive_uint16();
            return OperationDTO{.domain = INTERACT,
                                .action = INVENTORY,
                                .sub_action = sub_action,
                                .target_id = object_id,
                                .pos_x = pos_x,
                                .pos_y = pos_y};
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
        return OperationDTO{.domain = INTERACT, .action = BED};
    };
}

Chat::Chat(Socket&& socket): Deserializer(std::move(socket)) {
    actionDispatcher[MERCHANT_CHAT] = [this]() {
        uint16_t merchant_id = protocol.receive_uint16();
        std::string message = protocol.receive_string();
        return OperationDTO{.domain = CHAT,
                            .action = MERCHANT_CHAT,
                            .target_id = merchant_id,
                            .message = std::move(message)};
    };

    actionDispatcher[PLAYER_CHAT] = [this]() {
        uint8_t chat_mode = protocol.receive_uint8();
        std::string message = protocol.receive_string();
        switch (chat_mode) {
        case PRIVATE_CHAT: {
            uint16_t player_id = protocol.receive_uint16();
            return OperationDTO{.domain = CHAT,
                                .action = PLAYER_CHAT,
                                .sub_action = PRIVATE_CHAT,
                                .target_id = player_id,
                                .message = std::move(message)};
        }
        case CHEAT:
        case PUBLIC_CHAT:
            return OperationDTO{.domain = CHAT,
                                .action = PLAYER_CHAT,
                                .sub_action = chat_mode,
                                .target_id = NONE_ID,
                                .message = std::move(message)};
        default:
            throw std::runtime_error("Modo de chat invalido");
        }
    };
}

Settings::Settings(Socket&& socket): Deserializer(std::move(socket)) {
    for (uint8_t action : {SOUND_CONTROL, MUSIC_CONTROL}) {
        actionDispatcher[action] = [this, action]() {
            uint8_t sub_action = protocol.receive_uint8();
            return OperationDTO{.domain = SETTINGS, .action = action, .sub_action = sub_action};
        };
    }
    for (uint8_t action : {MULTIPLAYER, EXIT_GAME}) {
        actionDispatcher[action] = [action]() {
            return OperationDTO{.domain = SETTINGS, .action = action};
        };
    }
}