#include "server_deserializer.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

OperationDTO ServerDeserializer::build_2_bytes_dto(uint8_t domain, uint8_t action) {
    uint16_t val16 = protocol.receive_uint16();
    return OperationDTO{.domain = domain, .action = action, .target_id = val16};
}

std::vector<SkinLayerDTO> ServerDeserializer::receive_skin() {
    std::vector<SkinLayerDTO> skin;
    skin.reserve(SKIN_LAYER_COUNT);
    for (uint8_t i = 0; i < SKIN_LAYER_COUNT; i++) {
        uint8_t layer_id = protocol.receive_uint8();
        uint16_t custo_id = protocol.receive_uint16();
        skin.push_back(SkinLayerDTO{.layer_id = layer_id, .custo_id = custo_id});
    }
    return skin;
}

ServerDeserializer::ServerDeserializer(Protocol& protocol): protocol(protocol) {}

OperationDTO ServerDeserializer::deserialize() {
    uint8_t accion_id = protocol.receive_uint8();
    return actionDispatcher.at(accion_id)();
}

SessionAdmin_SD::SessionAdmin_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t action: {EXIT_CLIENT, LIST_MAPS}) {
        actionDispatcher[action] = [action]() {
            return OperationDTO{.domain = SESSION_ADMIN, .action = action};
        };
    }

    actionDispatcher[CREATE_GAME] = [this]() {
        std::string game_name = this->protocol.receive_string();
        std::string player_name = this->protocol.receive_string();
        uint8_t map_id = this->protocol.receive_uint8();
        std::vector<SkinLayerDTO> skin = receive_skin();
        return OperationDTO{.domain = SESSION_ADMIN,
                            .action = CREATE_GAME,
                            .game_name = std::move(game_name),
                            .player_name = std::move(player_name),
                            .map_id = map_id,
                            .skin = std::move(skin)};
    };

    actionDispatcher[JOIN_GAME] = [this]() {
        std::string join_code = this->protocol.receive_string();
        std::string player_name = this->protocol.receive_string();
        std::vector<SkinLayerDTO> skin = receive_skin();
        return OperationDTO{.domain = SESSION_ADMIN,
                            .action = JOIN_GAME,
                            .join_code = std::move(join_code),
                            .player_name = std::move(player_name),
                            .skin = std::move(skin)};
    };

    actionDispatcher[LIST_GAMES] = [this]() {
        std::string player_name = this->protocol.receive_string();
        return OperationDTO{.domain = SESSION_ADMIN,
                            .action = LIST_GAMES,
                            .player_name = std::move(player_name)};
    };

    actionDispatcher[LOAD_GAME] = [this]() { return build_2_bytes_dto(SESSION_ADMIN, LOAD_GAME); };
}

Movement_SD::Movement_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t dir: {UP, DOWN, RIGHT, LEFT}) {
        actionDispatcher[dir] = [dir]() {
            return OperationDTO{.domain = MOVEMENT, .action = dir};
        };
    }
}

Map_SD::Map_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t place: {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        actionDispatcher[place] = [place]() {
            return OperationDTO{.domain = MAP, .action = place};
        };
    }
}

Interact_SD::Interact_SD(Protocol& protocol): ServerDeserializer(protocol) {
    actionDispatcher[CHEST] = [this]() {
        uint8_t sub_action = this->protocol.receive_uint8();       // Guardar o agarrar objetos del cofre
        uint16_t object_id = this->protocol.receive_uint16();      // ID del elemento que forma parte de la accion
        uint16_t chest_id = this->protocol.receive_uint16();       // ID del cofre
        uint8_t moved_quantity = this->protocol.receive_uint8();   // Cantidad del objeto que se movio
        return OperationDTO{.domain = INTERACT,
                            .action = CHEST,
                            .sub_action = sub_action,
                            .target_id = object_id,
                            .sub_target_id = chest_id,
                            .moved_quantity = moved_quantity};
    };

    for (uint8_t entity: {PLAYER, CROP}) {
        actionDispatcher[entity] = [this, entity]() {
            uint8_t sub_action = this->protocol.receive_uint8();   // JUGADOR: Aceptar/rechazar regalo; CULTIVO: Regar/cosechar
            uint16_t target_id = this->protocol.receive_uint16();  // ID del jugador objetivo o del cultivo
            return OperationDTO{.domain = INTERACT,
                                .action = entity,
                                .sub_action = sub_action,
                                .target_id = target_id};
        };
    }

    actionDispatcher[PARCEL] = [this]() {
        uint8_t sub_action = this->protocol.receive_uint8();
        uint16_t parcel_id = this->protocol.receive_uint16();
        switch (sub_action) {
            case CULTIVATE: {
                uint8_t seed_id = this->protocol.receive_uint8();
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
        uint8_t sub_action = this->protocol.receive_uint8();
        uint16_t object_id = this->protocol.receive_uint16();
        switch (sub_action) {
            case OBJECT:
                return OperationDTO{.domain = INTERACT,
                                    .action = INVENTORY,
                                    .sub_action = sub_action,
                                    .target_id = object_id};
            case FURNITURE: {
                uint16_t pos_x = this->protocol.receive_uint16();
                uint16_t pos_y = this->protocol.receive_uint16();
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

    for (uint8_t entity: {MERCHANT, MONSTER, COW, MINE}) {  // tema bed
        actionDispatcher[entity] = [this, entity]() { return build_2_bytes_dto(INTERACT, entity); };
    }

    actionDispatcher[BED] = []() { return OperationDTO{.domain = INTERACT, .action = BED}; };
}

Chat_SD::Chat_SD(Protocol& protocol): ServerDeserializer(protocol) {
    actionDispatcher[MERCHANT_CHAT] = [this]() {
        uint16_t merchant_id = this->protocol.receive_uint16();    // ID del mercader
        std::string message = this->protocol.receive_string();     // Comando que se le envia
        return OperationDTO{.domain = CHAT,
                            .action = MERCHANT_CHAT,
                            .target_id = merchant_id,
                            .message = std::move(message)};
    };

    actionDispatcher[PLAYER_CHAT] = [this]() {
        uint8_t chat_mode = this->protocol.receive_uint8();
        std::string message = this->protocol.receive_string();
        switch (chat_mode) {
            case PRIVATE_CHAT: {
                uint16_t player_id = this->protocol.receive_uint16();  // ID del jugador al que se le envia msj privado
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
                                    .message = std::move(message)};  // Mensaje público o cheat
            default:
                throw std::runtime_error("Modo de chat invalido");
        }
    };
}

Settings_SD::Settings_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t action: {SOUND_CONTROL, MUSIC_CONTROL}) {
        actionDispatcher[action] = [this, action]() {
            uint8_t sub_action = this->protocol.receive_uint8();  // Subir o bajar musica o sonidos
            return OperationDTO{.domain = SETTINGS, .action = action, .sub_action = sub_action};
        };
    }
    for (uint8_t action: {MULTIPLAYER, EXIT_GAME}) {
        actionDispatcher[action] = [action]() {
            return OperationDTO{.domain = SETTINGS, .action = action};
        };
    }
}

DecreaseLife_SD::DecreaseLife_SD(Protocol& protocol): ServerDeserializer(protocol) {
    actionDispatcher[DECREASE_HP_ACT] = []() {
        return OperationDTO{.domain = DECREASE_HP, .action = DECREASE_HP_ACT};
    };
}
