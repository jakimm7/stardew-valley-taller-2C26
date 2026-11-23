#include "client_serializer.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

void ClientSerializer::send_2_strings(const std::string& string1, const std::string& string2) {
    protocol.send_string(string1);
    protocol.send_string(string2);
}

void ClientSerializer::send_sub_action_and_id(uint8_t sub_action, uint16_t id) {
    protocol.send_uint8(sub_action);
    protocol.send_uint16(id);
}

void ClientSerializer::dispatch_sub_action(const SubDispatcher& dispatcher,
                                           const OperationDTO& operationDTO,
                                           const std::string& error) {
    auto it = dispatcher.find(operationDTO.sub_action);
    if (it == dispatcher.end())
        throw ProtocolError(error);
    it->second(operationDTO);
}

ClientSerializer::ClientSerializer(Protocol& protocol): protocol(protocol), dto_codec(protocol) {}

void ClientSerializer::serialize(const OperationDTO& operationDTO) {
    protocol.send_uint8(operationDTO.action);
    auto it = actionDispatcher.find(operationDTO.action);
    if (it == actionDispatcher.end())
        throw ProtocolError::unknown_action(operationDTO.domain, operationDTO.action);
    it->second(operationDTO);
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
    for (uint8_t action: {UP, DOWN, RIGHT, LEFT, STOP}) {
        actionDispatcher[action] = [](const OperationDTO&) {};
    }
}

Map_CS::Map_CS(Protocol& protocol): ClientSerializer(protocol) {
    for (uint8_t action: {GO_FARM, GO_MARKET, GO_HOME, GO_MINE, OPEN_WORLD_MAP, CLOSE_WORLD_MAP}) {
        actionDispatcher[action] = [](const OperationDTO&) {};
    }
}

Interact_CS::Interact_CS(Protocol& protocol): ClientSerializer(protocol) {
    // Regalos. GIFT_OFFER: target_id = a quien, sub_target_id = slot a regalar.
    // GIFT_ACCEPT/GIFT_REJECT: target_id = quien hizo el regalo (sub_target_id se ignora).
    actionDispatcher[PLAYER] = [this](const OperationDTO& operationDTO) {
        send_sub_action_and_id(operationDTO.sub_action, operationDTO.target_id);
        this->protocol.send_uint16(operationDTO.sub_target_id);
    };

    actionDispatcher[CHEST] = [this](const OperationDTO& operationDTO) {
        // CHEST_OPEN/STORE/TAKE, SLOT de origen (inventario si se guarda, cofre si se saca)
        send_sub_action_and_id(operationDTO.sub_action, operationDTO.target_id);
        this->protocol.send_uint16(operationDTO.sub_target_id);  // CHEST_ID
        this->protocol.send_uint8(operationDTO.moved_quantity);  // 0 = todo el slot
    };

    SubDispatcher inventory_actions;
    inventory_actions[OBJECT] = [](const OperationDTO&) {};
    inventory_actions[FURNITURE] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.pos_x);
        this->protocol.send_uint16(operationDTO.pos_y);
    };

    actionDispatcher[INVENTORY] = [this, inventory_actions = std::move(inventory_actions)](
                                          const OperationDTO& operationDTO) {
        send_sub_action_and_id(operationDTO.sub_action,
                               operationDTO.target_id);  // OBJECT/FURNITURE, SLOT_ID
        dispatch_sub_action(inventory_actions, operationDTO, "Objeto para interactuar invalido");
    };

    actionDispatcher[BED] = [](const OperationDTO&) {};

    actionDispatcher[MERCHANT] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.target_id);  // MERCHANT_ID
    };

    actionDispatcher[LOOT] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.target_id);  // LOOT_ID
    };

    actionDispatcher[COMMUNITY_CENTER] = [this](const OperationDTO& operationDTO) {
        send_sub_action_and_id(operationDTO.sub_action, operationDTO.target_id);
    };

    actionDispatcher[DECORATION] = [this](const OperationDTO& operationDTO) {
        send_sub_action_and_id(operationDTO.sub_action, operationDTO.target_id);
        this->protocol.send_uint16(operationDTO.pos_x);
        this->protocol.send_uint16(operationDTO.pos_y);
    };
}

Chat_CS::Chat_CS(Protocol& protocol): ClientSerializer(protocol) {
    actionDispatcher[MERCHANT_CHAT] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.target_id);
        this->protocol.send_string(operationDTO.message);
    };

    SubDispatcher chat_modes;
    chat_modes[PRIVATE_CHAT] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_string(operationDTO.player_name);  // nombre del destinatario
    };
    chat_modes[PUBLIC_CHAT] = [](const OperationDTO&) {};

    actionDispatcher[PLAYER_CHAT] =
            [this, chat_modes = std::move(chat_modes)](const OperationDTO& operationDTO) {
                this->protocol.send_uint8(operationDTO.sub_action);  // CHAT_MODE
                this->protocol.send_string(operationDTO.message);    // mensaje
                dispatch_sub_action(chat_modes, operationDTO, "Modo de chat invalido");
            };
}

Settings_CS::Settings_CS(Protocol& protocol): ClientSerializer(protocol) {
    for (uint8_t action: {MULTIPLAYER, EXIT_GAME, PAUSE_GAME, RESUME_GAME}) {
        actionDispatcher[action] = [](const OperationDTO&) {};
    }
}

Cheats_CS::Cheats_CS(Protocol& protocol): ClientSerializer(protocol) {
    for (uint8_t action: {SET_HP, SET_ENERGY, ADD_GOLD, REMOVE_GOLD}) {
        actionDispatcher[action] = [this](const OperationDTO& operation_dto) {
            this->protocol.send_uint16(operation_dto.cheat_amount);
        };
    }

    actionDispatcher[COMPLETE_BUNDLE] = [this](const OperationDTO& operation_dto) {
        this->protocol.send_uint8(operation_dto.sub_action);
    };

    for (uint8_t action:
         {COMPLETE_ALL_BUNDLES, COMPLETE_DUNGEON_LVL, CARE_ALL_CROPS, CARE_ALL_ANIMALS}) {
        actionDispatcher[action] = [this](const OperationDTO&) {};
    }
}
