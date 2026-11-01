#include "client_serializer.h"

#include <stdexcept>

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

void ClientSerializer::send_2_strings(const std::string& string1, const std::string& string2) {
    protocol.send_string(string1);
    protocol.send_string(string2);
}

void ClientSerializer::send_3_bytes(uint8_t byte, uint16_t id) {
    protocol.send_uint8(byte);
    protocol.send_uint16(id);
}

void ClientSerializer::send_skin(const std::vector<SkinLayerDTO>& skin) {
    for (uint8_t i = 0; i < SKIN_LAYER_COUNT; i++) {
        uint8_t layer_id = (i < skin.size()) ? skin[i].layer_id : i;
        uint16_t custo_id = (i < skin.size()) ? skin[i].custo_id : 0;
        send_3_bytes(layer_id, custo_id);
    }
}

ClientSerializer::ClientSerializer(Protocol& protocol): protocol(protocol), dto_codec(protocol) {}

void ClientSerializer::serialize(const OperationDTO& operationDTO) {
    protocol.send_uint8(operationDTO.action);
    actionDispatcher.at(operationDTO.action)(operationDTO);
}

SessionAdmin_CS::SessionAdmin_CS(Protocol& protocol): ClientSerializer(protocol) {
    actionDispatcher[CREATE_GAME] = [this](const OperationDTO& operationDTO) {
        send_2_strings(operationDTO.game_name, operationDTO.player_name);
        this->protocol.send_uint8(operationDTO.map_id);
        this->dto_codec.send_skin(operationDTO.skin);
    };

    actionDispatcher[JOIN_GAME] = [this](const OperationDTO& operationDTO) {
        send_2_strings(operationDTO.join_code, operationDTO.player_name);
        this->dto_codec.send_skin(operationDTO.skin);
    };

    actionDispatcher[LOAD_GAME] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.target_id);
    };

    for (uint8_t action: {EXIT_CLIENT, LIST_MAPS}) {
        actionDispatcher[action] = [](const OperationDTO&) {};
    }

    actionDispatcher[LIST_GAMES] = [this](const OperationDTO& operation_dto) {
        this->protocol.send_string(operation_dto.player_name);
    };
}

Movement_CS::Movement_CS(Protocol& protocol): ClientSerializer(protocol) {
    for (uint8_t action: {UP, DOWN, RIGHT, LEFT}) {
        actionDispatcher[action] = [](const OperationDTO&) {};
    }
}

Map_CS::Map_CS(Protocol& protocol): ClientSerializer(protocol) {
    for (uint8_t action: {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        actionDispatcher[action] = [](const OperationDTO&) {};
    }
}

Interact_CS::Interact_CS(Protocol& protocol): ClientSerializer(protocol) {
    for (uint8_t action: {MERCHANT, MONSTER, COW, MINE}) {
        actionDispatcher[action] = [this](const OperationDTO& operationDTO) {
            this->protocol.send_uint16(operationDTO.target_id);
        };
    }

    for (uint8_t action: {PLAYER, CROP}) {
        actionDispatcher[action] = [this](const OperationDTO& operationDTO) {
            send_3_bytes(operationDTO.sub_action, operationDTO.target_id);
        };
    }

    actionDispatcher[CHEST] = [this](const OperationDTO& operationDTO) {
        send_3_bytes(operationDTO.sub_action, operationDTO.target_id);
        this->protocol.send_uint16(operationDTO.sub_target_id);
        this->protocol.send_uint8(operationDTO.moved_quantity);
    };

    actionDispatcher[PARCEL] = [this](const OperationDTO& operationDTO) {
        send_3_bytes(operationDTO.sub_action, operationDTO.target_id);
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

    actionDispatcher[INVENTORY] = [this](const OperationDTO& operationDTO) {
        send_3_bytes(operationDTO.sub_action, operationDTO.target_id);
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

    actionDispatcher[BED] = [](const OperationDTO&) {};
}

Chat_CS::Chat_CS(Protocol& protocol): ClientSerializer(protocol) {
    actionDispatcher[MERCHANT_CHAT] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.target_id);
        this->protocol.send_string(operationDTO.message);
    };

    actionDispatcher[PLAYER_CHAT] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint8(operationDTO.sub_action); // modo de mensaje
        this->protocol.send_string(operationDTO.message); // mensaje
        switch (operationDTO.sub_action) {
            case PRIVATE_CHAT: {
                this->protocol.send_string(operationDTO.player_name); // sender name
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

Settings_CS::Settings_CS(Protocol& protocol): ClientSerializer(protocol) {
    for (uint8_t action: {SOUND_CONTROL, MUSIC_CONTROL}) {
        actionDispatcher[action] = [this](const OperationDTO& operationDTO) {
            this->protocol.send_uint8(operationDTO.sub_action);
        };
    }

    for (uint8_t action: {MULTIPLAYER, EXIT_GAME}) {
        actionDispatcher[action] = [](const OperationDTO&) {};
    }
}

DecreaseLife_CS::DecreaseLife_CS(Protocol& protocol): ClientSerializer(protocol) {
    actionDispatcher[DECREASE_HP_ACT] = [](const OperationDTO&) {};
}
