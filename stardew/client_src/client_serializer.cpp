#include "client_serializer.h"

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

void Serializer::send_2_strings(std::string& string1, std::string& string2) {
    protocol.send_string(string1);
    protocol.send_string(string2);
}

Serializer::Serializer(Protocol& protocol): protocol(protocol) {}

void Serializer::serialize(OperationDTO& operationDTO) {
    protocol.send_uint8(operationDTO.action);
    actionDispatcher.at(operationDTO.action)(operationDTO);
}

SessionAdmin_S::SessionAdmin_S(Protocol& protocol) : Serializer(protocol) {
    actionDispatcher[CREATE_GAME] = [this](OperationDTO& operationDTO) {
        send_2_strings(operationDTO.game_name, operationDTO.player_name);
        this->protocol.send_uint8(operationDTO.map_id);
    };

    actionDispatcher[JOIN_GAME] = [this](OperationDTO& operationDTO) {
        send_2_strings(operationDTO.join_code, operationDTO.player_name);
    };

    actionDispatcher[LOAD_GAME] = [this](OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.target_id);
    };

    for (uint8_t action: {EXIT_CLIENT, LIST_MAPS}) {
        actionDispatcher[action] = [this](OperationDTO& operationDTO) {};
    }

    actionDispatcher[LIST_GAMES] = [this](OperationDTO& operation_dto) {
        this->protocol.send_string(operation_dto.player_name);
    };
}

Movement_S::Movement_S(Protocol& protocol) : Serializer(protocol) {
    for (uint8_t action: {UP, DOWN, RIGHT, LEFT}) {
        actionDispatcher[action] = [this](OperationDTO& operationDTO) {};
    }
}

Map_S::Map_S(Protocol& protocol) : Serializer(protocol) {
    for (uint8_t action: {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        actionDispatcher[action] = [this](OperationDTO& operationDTO) {};
    }
}

Interact_S::Interact_S(Protocol& protocol) : Serializer(protocol) {
    for (uint8_t action: {MERCHANT, MONSTER, COW, MINE}) {
        actionDispatcher[action] = [this](OperationDTO& operationDTO) {
            this->protocol.send_uint16(operationDTO.target_id);
        };
    }

    for (uint8_t action: {PLAYER, CROP}) {
        actionDispatcher[action] = [this](OperationDTO& operationDTO) {
            this->protocol.send_uint8(operationDTO.sub_action);
            this->protocol.send_uint16(operationDTO.target_id);
        };
    }

    actionDispatcher[CHEST] = [this](OperationDTO& operationDTO) {
        this->protocol.send_uint8(operationDTO.sub_action);
        this->protocol.send_uint16(operationDTO.target_id);
        this->protocol.send_uint16(operationDTO.sub_target_id);
        this->protocol.send_uint8(operationDTO.moved_quantity);
    };

    actionDispatcher[PARCEL] = [this](OperationDTO& operationDTO) {
        this->protocol.send_uint8(operationDTO.sub_action);
        this->protocol.send_uint16(operationDTO.target_id);
        switch (operationDTO.sub_action) {
        case CULTIVATE: {
            this->protocol.send_uint8(operationDTO.sub_target_id);
            break;
        }
        case TILL:
            break;
        default:
            throw std::runtime_error("Acción para interactuar con parcela invalida");
        }
    };

    actionDispatcher[INVENTORY] = [this](OperationDTO& operationDTO) {
        this->protocol.send_uint8(operationDTO.sub_action);
        this->protocol.send_uint16(operationDTO.target_id);
        switch (operationDTO.sub_action) {
        case FURNITURE: {
            this->protocol.send_uint16(operationDTO.pos_x);
            this->protocol.send_uint16(operationDTO.pos_y);
            break;
            }
        case OBJECT:
            break;
        default:
            throw std::runtime_error("Acción para interactuar con inventario invalida");
        }
    };

    actionDispatcher[BED] = [this](OperationDTO& operationDTO) {};
}

Chat_S::Chat_S(Protocol& protocol) : Serializer(protocol) {
    actionDispatcher[MERCHANT_CHAT] = [this](OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.target_id);
        this->protocol.send_string(operationDTO.message);
    };

    actionDispatcher[PLAYER_CHAT] = [this](OperationDTO& operationDTO) {
        this->protocol.send_uint8(operationDTO.sub_action);
        this->protocol.send_string(operationDTO.message);
        switch (operationDTO.sub_action) {
        case PRIVATE_CHAT: {
            this->protocol.send_uint16(operationDTO.target_id);
            break;
        }
        case CHEAT:
        case PUBLIC_CHAT: {
            break;
        }
        default:
            throw std::runtime_error("Mode de chat invalido");
        }
    };
}

Settings_S::Settings_S(Protocol& protocol) : Serializer(protocol) {
    for (uint8_t action: {SOUND_CONTROL, MUSIC_CONTROL}) {
        actionDispatcher[action] = [this](OperationDTO& operationDTO) {
            this->protocol.send_uint8(operationDTO.sub_action);
        };
    }

    for (uint8_t action: {MULTIPLAYER, EXIT_GAME}) {
        actionDispatcher[action] = [this](OperationDTO& operationDTO) {};
    }
}

