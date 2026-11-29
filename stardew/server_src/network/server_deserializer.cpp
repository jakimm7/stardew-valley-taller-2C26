#include "server_deserializer.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

void ServerDeserializer::dispatch_sub_action(const SubDispatcher& dispatcher, OperationDTO& dto,
                                             const std::string& error) {
    auto it = dispatcher.find(dto.sub_action);
    if (it == dispatcher.end())
        throw ProtocolError(error);
    it->second(dto);
}

ServerDeserializer::ServerDeserializer(Protocol& protocol):
        protocol(protocol), dto_codec(protocol) {}

OperationDTO ServerDeserializer::deserialize(uint8_t domain) {
    uint8_t action = protocol.receive_uint8();
    auto it = actionDispatcher.find(action);
    if (it == actionDispatcher.end())
        throw ProtocolError::unknown_action(domain, action);
    return it->second();
}

SessionAdmin_SD::SessionAdmin_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t action: {EXIT_CLIENT, LIST_MAPS}) {
        this->actionDispatcher[action] = [action]() {
            return OperationDTO{.domain = SESSION_ADMIN, .action = action};
        };
    }

    this->actionDispatcher[CREATE_GAME] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = SESSION_ADMIN;
        operationDTO.action = CREATE_GAME;
        operationDTO.game_name = this->protocol.receive_string();
        operationDTO.player_name = this->protocol.receive_string();
        operationDTO.map_id = this->protocol.receive_uint8();
        operationDTO.skin = this->dto_codec.receive_skin();
        return operationDTO;
    };

    this->actionDispatcher[JOIN_GAME] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = SESSION_ADMIN;
        operationDTO.action = JOIN_GAME;
        operationDTO.join_code = this->protocol.receive_string();
        operationDTO.player_name = this->protocol.receive_string();
        operationDTO.skin = this->dto_codec.receive_skin();
        return operationDTO;
    };

    this->actionDispatcher[LIST_GAMES] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = SESSION_ADMIN;
        operationDTO.action = LIST_GAMES;
        operationDTO.player_name = this->protocol.receive_string();
        return operationDTO;
    };

    this->actionDispatcher[LOAD_GAME] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = SESSION_ADMIN;
        operationDTO.action = LOAD_GAME;
        operationDTO.target_id = this->protocol.receive_uint16();  // GAME_ID
        return operationDTO;
    };
}

Movement_SD::Movement_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t dir: {UP, DOWN, RIGHT, LEFT, STOP}) {
        this->actionDispatcher[dir] = [dir]() {
            return OperationDTO{.domain = MOVEMENT, .action = dir};
        };
    }
}

Map_SD::Map_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t place: {OPEN_WORLD_MAP, CLOSE_WORLD_MAP}) {
        this->actionDispatcher[place] = [place]() {
            return OperationDTO{.domain = MAP, .action = place};
        };
    }
}

Interact_SD::Interact_SD(Protocol& protocol): ServerDeserializer(protocol) {
    this->actionDispatcher[CHEST] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = CHEST;
        operationDTO.sub_action = this->protocol.receive_uint8();  // guardar o agarrar del cofre
        // SLOT de origen: del inventario si se guarda, del cofre si se agarra
        operationDTO.target_id = this->protocol.receive_uint16();
        operationDTO.sub_target_id = this->protocol.receive_uint16();  // CHEST_ID
        operationDTO.moved_quantity = this->protocol.receive_uint8();  // unidades que se mueven
        return operationDTO;
    };

    this->actionDispatcher[PLAYER] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = PLAYER;
        // Regalos: GIFT_OFFER, GIFT_ACCEPT o GIFT_REJECT
        operationDTO.sub_action = this->protocol.receive_uint8();
        // OFFER: a quien se le regala. ACCEPT/REJECT: quien hizo el regalo
        operationDTO.target_id = this->protocol.receive_uint16();
        operationDTO.sub_target_id = this->protocol.receive_uint16();  // OFFER: slot a regalar
        return operationDTO;
    };

    SubDispatcher inventory_actions;
    inventory_actions[OBJECT] = [](OperationDTO&) {};
    inventory_actions[FURNITURE] = [this](OperationDTO& operationDTO) {
        operationDTO.pos_x = this->protocol.receive_uint16();
        operationDTO.pos_y = this->protocol.receive_uint16();
    };

    this->actionDispatcher[INVENTORY] = [this, inventory_actions = std::move(inventory_actions)]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = INVENTORY;
        operationDTO.sub_action = this->protocol.receive_uint8();  // OBJECT o FURNITURE
        operationDTO.target_id = this->protocol.receive_uint16();  // SLOT DEL INVENTARIO
        dispatch_sub_action(inventory_actions, operationDTO, "Objeto para interactuar invalido");
        return operationDTO;
    };

    this->actionDispatcher[MERCHANT] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = MERCHANT;
        operationDTO.target_id = this->protocol.receive_uint16();
        return operationDTO;
    };

    this->actionDispatcher[BED] = []() { return OperationDTO{.domain = INTERACT, .action = BED}; };

    this->actionDispatcher[WARP] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = WARP;
        operationDTO.target_id = this->protocol.receive_uint16();
        return operationDTO;
    };

    this->actionDispatcher[LOOT] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = LOOT;
        operationDTO.target_id = this->protocol.receive_uint16();  // LOOT_ID
        return operationDTO;
    };

    this->actionDispatcher[COMMUNITY_CENTER] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = COMMUNITY_CENTER;
        operationDTO.sub_action = this->protocol.receive_uint8();
        operationDTO.target_id = this->protocol.receive_uint16();
        return operationDTO;
    };

    this->actionDispatcher[DECORATION] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = DECORATION;
        operationDTO.sub_action = this->protocol.receive_uint8();  // PICK_UP, MOVE o BED_MOVE
        operationDTO.target_id = this->protocol.receive_uint16();  // id del mueble
        operationDTO.pos_x = this->protocol.receive_uint16();
        operationDTO.pos_y = this->protocol.receive_uint16();
        return operationDTO;
    };
}

Chat_SD::Chat_SD(Protocol& protocol): ServerDeserializer(protocol) {
    this->actionDispatcher[MERCHANT_CHAT] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = CHAT;
        operationDTO.action = MERCHANT_CHAT;
        operationDTO.target_id = this->protocol.receive_uint16();  // MERCHANT_ID
        operationDTO.message = this->protocol.receive_string();    // comando que se le envia
        return operationDTO;
    };

    SubDispatcher chat_modes;
    chat_modes[PRIVATE_CHAT] = [this](OperationDTO& operationDTO) {
        operationDTO.player_name = this->protocol.receive_string();  // nombre del destinatario
    };
    chat_modes[PUBLIC_CHAT] = [](OperationDTO& operationDTO) { operationDTO.target_id = NONE_ID; };

    this->actionDispatcher[PLAYER_CHAT] = [this, chat_modes = std::move(chat_modes)]() {
        OperationDTO operationDTO;
        operationDTO.domain = CHAT;
        operationDTO.action = PLAYER_CHAT;
        operationDTO.sub_action = this->protocol.receive_uint8();  // CHAT_MODE
        operationDTO.message = this->protocol.receive_string();
        dispatch_sub_action(chat_modes, operationDTO, "Modo de chat invalido");
        return operationDTO;
    };
}

Settings_SD::Settings_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t action: {MULTIPLAYER, EXIT_GAME, PAUSE_GAME, RESUME_GAME}) {
        this->actionDispatcher[action] = [action]() {
            return OperationDTO{.domain = SETTINGS, .action = action};
        };
    }
}

Cheats_SD::Cheats_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t action: {SET_HP, SET_ENERGY, ADD_GOLD, REMOVE_GOLD}) {
        this->actionDispatcher[action] = [this, action]() {
            return OperationDTO{.domain = CHEAT,
                                .action = action,
                                .cheat_amount = this->protocol.receive_uint16()};
        };
    }

    this->actionDispatcher[COMPLETE_BUNDLE] = [this]() {
        return OperationDTO{.domain = CHEAT,
                            .action = COMPLETE_BUNDLE,
                            .sub_action = this->protocol.receive_uint8()};
    };

    for (uint8_t action:
         {COMPLETE_ALL_BUNDLES, COMPLETE_DUNGEON_LVL, CARE_ALL_CROPS, CARE_ALL_ANIMALS}) {
        this->actionDispatcher[action] = [this, action]() {
            return OperationDTO{.domain = CHEAT, .action = action};
        };
    }
}
