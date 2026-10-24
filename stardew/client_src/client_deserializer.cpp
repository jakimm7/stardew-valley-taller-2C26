#include "client_deserializer.h"
#include <utility>
#include <stdexcept>
#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

OperationDTO ClientDeserializer::build_2_bytes_dto(Protocol& protocol, uint8_t domain, uint8_t action) {
    uint16_t val16 = protocol.receive_uint16();
    return OperationDTO{.domain = domain, .action = action, .target_id = val16};
}

ClientDeserializer::ClientDeserializer(Protocol& protocol): protocol(protocol) {}

OperationDTO ClientDeserializer::deserialize() {
    uint8_t accion_id = protocol.receive_uint8();
    return actionDispatcher.at(accion_id)(protocol);
}

SessionAdmin_CD::SessionAdmin_CD(Protocol& protocol): ClientDeserializer(protocol) {
    actionDispatcher[LIST_MAPS] = [](Protocol&) {
        return OperationDTO{.domain = SESSION_ADMIN, .action = LIST_MAPS};
    };

    actionDispatcher[CREATE_GAME] = [](Protocol& protocol) {
        std::string game_name = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        uint8_t map_id = protocol.receive_uint8();
        return OperationDTO{.domain = SESSION_ADMIN,
                            .action = CREATE_GAME,
                            .map_id = map_id,
                            .game_name = std::move(game_name),
                            .player_name = std::move(player_name)};
    };

    actionDispatcher[JOIN_GAME] = [](Protocol& protocol) {
        std::string join_code = protocol.receive_string();
        std::string player_name = protocol.receive_string();
        return OperationDTO{.domain = SESSION_ADMIN,
                            .action = JOIN_GAME,
                            .player_name = std::move(player_name),
                            .join_code = std::move(join_code)};
    };

    for (uint8_t action : {LIST_GAMES, LOAD_GAME}) {
        actionDispatcher[action] = [action](Protocol& protocol) {
            return build_2_bytes_dto(protocol, SESSION_ADMIN, action);
        };
    }
}

Movement_CD::Movement_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t dir : {UP, DOWN, RIGHT, LEFT}) {
        actionDispatcher[dir] = [dir](Protocol&) {
            return OperationDTO{.domain = MOVEMENT, .action = dir};
        };
    }
}

Map_CD::Map_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t place : {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        actionDispatcher[place] = [place](Protocol&) {
            return OperationDTO{.domain = MAP, .action = place};
        };
    }
}

Interact_CD::Interact_CD(Protocol& protocol): ClientDeserializer(protocol) {
    actionDispatcher[CHEST] = [](Protocol& protocol) {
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
        actionDispatcher[entity] = [entity](Protocol& protocol) {
            uint8_t sub_action = protocol.receive_uint8();
            uint16_t target_id = protocol.receive_uint16();
            return OperationDTO{.domain = INTERACT,
                                .action = entity,
                                .sub_action = sub_action,
                                .target_id = target_id};
        };
    }

    actionDispatcher[PARCEL] = [](Protocol& protocol) {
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

    actionDispatcher[INVENTORY] = [](Protocol& protocol) {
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
        actionDispatcher[entity] = [entity](Protocol& protocol) {
            return build_2_bytes_dto(protocol, INTERACT, entity);
        };
    }

    actionDispatcher[BED] = [](Protocol&) {
        return OperationDTO{.domain = INTERACT, .action = BED};
    };
}

Chat_CD::Chat_CD(Protocol& protocol): ClientDeserializer(protocol) {
    actionDispatcher[MERCHANT_CHAT] = [](Protocol& protocol) {
        uint16_t merchant_id = protocol.receive_uint16();
        std::string message = protocol.receive_string();
        return OperationDTO{.domain = CHAT,
                            .action = MERCHANT_CHAT,
                            .target_id = merchant_id,
                            .message = std::move(message)};
    };

    actionDispatcher[PLAYER_CHAT] = [](Protocol& protocol) {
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

Settings_CD::Settings_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t action : {SOUND_CONTROL, MUSIC_CONTROL}) {
        actionDispatcher[action] = [action](Protocol& protocol) {
            uint8_t sub_action = protocol.receive_uint8();
            return OperationDTO{.domain = SETTINGS, .action = action, .sub_action = sub_action};
        };
    }
    for (uint8_t action : {MULTIPLAYER, EXIT_GAME}) {
        actionDispatcher[action] = [action](Protocol&) {
            return OperationDTO{.domain = SETTINGS, .action = action};
        };
    }
}