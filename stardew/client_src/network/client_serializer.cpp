#include "client_serializer.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

void ClientSerializer::send_2_strings(const std::string& string1, const std::string& string2) {
    protocol.send_string(string1);
    protocol.send_string(string2);
}

void ClientSerializer::send_3_bytes(uint8_t byte, uint16_t id) {
    protocol.send_uint8(byte);
    protocol.send_uint16(id);
}

void ClientSerializer::dispatch_sub_action(const SubDispatcher& dispatcher,
                                           const OperationDTO& operationDTO,
                                           const std::string& error) {
    auto it = dispatcher.find(operationDTO.sub_action);
    if (it == dispatcher.end())
        throw std::runtime_error(error);
    it->second(operationDTO);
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
    // for (uint8_t action: {MERCHANT, MONSTER, COW, MINE}) {
    //     actionDispatcher[action] = [this](const OperationDTO& operationDTO) {
    //         this->protocol.send_uint16(operationDTO.target_id);
    //     };
    // }

    // for (uint8_t action: {PLAYER, CROP}) {
    //     actionDispatcher[action] = [this](const OperationDTO& operationDTO) {
    //         send_3_bytes(operationDTO.sub_action, operationDTO.target_id);
    //     };
    // }

    // actionDispatcher[CHEST] = [this](const OperationDTO& operationDTO) {
    //     // guardar/agarrar, SLOT de origen (inventario si se guarda, cofre si se agarra)
    //     send_3_bytes(operationDTO.sub_action, operationDTO.target_id);
    //     this->protocol.send_uint16(operationDTO.sub_target_id);  // CHEST_ID
    //     this->protocol.send_uint8(operationDTO.moved_quantity);
    // };

    // SubDispatcher parcel_actions;
    // parcel_actions[CULTIVATE] = [this](const OperationDTO& operationDTO) {
    //     // SLOT del inventario donde esta la semilla
    //     this->protocol.send_uint16(operationDTO.sub_target_id);
    // };
    // parcel_actions[TILL] = [](const OperationDTO&) {};
    //
    // actionDispatcher[PARCEL] = [this, parcel_actions = std::move(parcel_actions)](
    //                                    const OperationDTO& operationDTO) {
    //     // CULTIVATE/TILL, PARCEL_ID
    //     send_3_bytes(operationDTO.sub_action, operationDTO.target_id);
    //     dispatch_sub_action(parcel_actions, operationDTO,
    //                         "Acción para interactuar con parcela invalida");
    // };

    SubDispatcher inventory_actions;
    inventory_actions[OBJECT] = [](const OperationDTO&) {};
    inventory_actions[FURNITURE] = [this](const OperationDTO& operationDTO) {
        this->protocol.send_uint16(operationDTO.pos_x);
        this->protocol.send_uint16(operationDTO.pos_y);
    };

    actionDispatcher[INVENTORY] = [this, inventory_actions = std::move(inventory_actions)](
                                          const OperationDTO& operationDTO) {
        send_3_bytes(operationDTO.sub_action,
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
    for (uint8_t mode: {PUBLIC_CHAT, CHEAT}) {  // mensaje publico o cheat: no mandan nada extra
        chat_modes[mode] = [](const OperationDTO&) {};
    }

    actionDispatcher[PLAYER_CHAT] =
            [this, chat_modes = std::move(chat_modes)](const OperationDTO& operationDTO) {
                this->protocol.send_uint8(operationDTO.sub_action);  // CHAT_MODE
                this->protocol.send_string(operationDTO.message);    // mensaje
                dispatch_sub_action(chat_modes, operationDTO, "Modo de chat invalido");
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

DecreaseEnergy_CS::DecreaseEnergy_CS(Protocol& protocol): ClientSerializer(protocol) {
    actionDispatcher[DECREASE_ENERGY_ACT] = [](const OperationDTO&) {};
}

IncreaseGold_CS::IncreaseGold_CS(Protocol& protocol): ClientSerializer(protocol) {
    actionDispatcher[INCREASE_GOLD_ACT] = [](const OperationDTO&) {};
}
