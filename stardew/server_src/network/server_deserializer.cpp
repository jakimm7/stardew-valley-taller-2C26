#include "server_deserializer.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

void ServerDeserializer::dispatch_sub_action(const SubDispatcher& dispatcher, OperationDTO& dto,
                                             const std::string& error) {
    auto it = dispatcher.find(dto.sub_action);
    if (it == dispatcher.end())
        throw std::runtime_error(error);
    it->second(dto);
}

ServerDeserializer::ServerDeserializer(Protocol& protocol):
        protocol(protocol), dto_codec(protocol) {}

OperationDTO ServerDeserializer::deserialize() {
    uint8_t action_id = this->protocol.receive_uint8();
    return this->actionDispatcher.at(action_id)();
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
    for (uint8_t dir: {UP, DOWN, RIGHT, LEFT}) {
        this->actionDispatcher[dir] = [dir]() {
            return OperationDTO{.domain = MOVEMENT, .action = dir};
        };
    }
}

Map_SD::Map_SD(Protocol& protocol): ServerDeserializer(protocol) {
    for (uint8_t place: {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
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

    for (uint8_t entity: {PLAYER, CROP}) {
        this->actionDispatcher[entity] = [this, entity]() {
            OperationDTO operationDTO;
            operationDTO.domain = INTERACT;
            operationDTO.action = entity;
            // PLAYER: aceptar/rechazar regalo; CROP: regar/cosechar
            operationDTO.sub_action = this->protocol.receive_uint8();
            operationDTO.target_id = this->protocol.receive_uint16();  // PLAYER_ID o CROP_ID
            return operationDTO;
        };
    }

    SubDispatcher parcel_actions;
    parcel_actions[CULTIVATE] = [this](OperationDTO& operationDTO) {
        // SLOT del inventario donde esta la semilla
        operationDTO.sub_target_id = this->protocol.receive_uint16();
    };
    parcel_actions[TILL] = [](OperationDTO&) {};

    this->actionDispatcher[PARCEL] = [this, parcel_actions = std::move(parcel_actions)]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = PARCEL;
        operationDTO.sub_action = this->protocol.receive_uint8();  // CULTIVATE o TILL
        operationDTO.target_id = this->protocol.receive_uint16();  // PARCEL_ID
        dispatch_sub_action(parcel_actions, operationDTO,
                            "Acción para interactuar con parcela invalida");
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

    for (uint8_t entity: {MERCHANT, MONSTER, COW, MINE}) {  // tema bed
        this->actionDispatcher[entity] = [this, entity]() {
            OperationDTO operationDTO;
            operationDTO.domain = INTERACT;
            operationDTO.action = entity;
            operationDTO.target_id =
                    this->protocol.receive_uint16();  // ID del mercader/monstruo/vaca/mina
            return operationDTO;
        };
    }

    this->actionDispatcher[BED] = []() { return OperationDTO{.domain = INTERACT, .action = BED}; };

    this->actionDispatcher[LOOT] = [this]() {
        OperationDTO operationDTO;
        operationDTO.domain = INTERACT;
        operationDTO.action = LOOT;
        operationDTO.target_id = this->protocol.receive_uint16();  // LOOT_ID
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
    for (uint8_t mode: {PUBLIC_CHAT, CHEAT}) {  // mensaje publico o cheat
        chat_modes[mode] = [](OperationDTO& operationDTO) { operationDTO.target_id = NONE_ID; };
    }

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
    for (uint8_t action: {SOUND_CONTROL, MUSIC_CONTROL}) {
        this->actionDispatcher[action] = [this, action]() {
            OperationDTO operationDTO;
            operationDTO.domain = SETTINGS;
            operationDTO.action = action;
            operationDTO.sub_action = this->protocol.receive_uint8();  // subir o bajar el volumen
            return operationDTO;
        };
    }
    for (uint8_t action: {MULTIPLAYER, EXIT_GAME, PAUSE_GAME, RESUME_GAME}) {
        this->actionDispatcher[action] = [action]() {
            return OperationDTO{.domain = SETTINGS, .action = action};
        };
    }
}

DecreaseLife_SD::DecreaseLife_SD(Protocol& protocol): ServerDeserializer(protocol) {
    this->actionDispatcher[DECREASE_HP_ACT] = []() {
        return OperationDTO{.domain = DECREASE_HP, .action = DECREASE_HP_ACT};
    };
}

DecreaseEnergy_SD::DecreaseEnergy_SD(Protocol& protocol): ServerDeserializer(protocol) {
    this->actionDispatcher[DECREASE_ENERGY_ACT] = []() {
        return OperationDTO{.domain = DECREASE_ENERGY, .action = DECREASE_ENERGY_ACT};
    };
}

IncreaseGold_SD::IncreaseGold_SD(Protocol& protocol): ServerDeserializer(protocol) {
    this->actionDispatcher[INCREASE_GOLD_ACT] = []() {
        return OperationDTO{.domain = INCREASE_GOLD, .action = INCREASE_GOLD_ACT};
    };
}
