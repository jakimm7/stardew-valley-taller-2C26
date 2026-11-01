#include "server_serializer.h"

#include <vector>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

ServerSerializer::ServerSerializer(Protocol& protocol): protocol(protocol), dto_codec(protocol) {}

void ServerSerializer::serialize(const ServerResponseDTO& dto) {
    protocol.send_uint8(dto.action);
    actionDispatcher.at(dto.action)(dto);
}

SessionAdmin_SS::SessionAdmin_SS(Protocol& protocol): ServerSerializer(protocol) {
    for (uint8_t action: {CREATE_GAME, JOIN_GAME, LOAD_GAME}) {
        actionDispatcher[action] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint8(dto.status);
            this->protocol.send_uint16(dto.target_id);
            this->protocol.send_uint16(dto.actor_id);
            this->protocol.send_uint8(dto.map_id);
            this->protocol.send_string(dto.message);
        };
    }

    actionDispatcher[LIST_MAPS] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(static_cast<uint16_t>(dto.maps.size()));
        for (const auto& map: dto.maps) {
            this->protocol.send_uint8(map.map_id);
            this->protocol.send_string(map.name);
        }
    };

    actionDispatcher[LIST_GAMES] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(static_cast<uint16_t>(dto.games.size()));
        for (const auto& game: dto.games) {
            this->protocol.send_uint16(game.game_id);
            this->protocol.send_string(game.game_name);
            this->protocol.send_uint8(game.players_count);
            this->protocol.send_string(game.char_name);
            this->dto_codec.send_skin(game.skin);
            this->protocol.send_uint8(game.is_multiplayer ? 1 : 0);
        }
    };
}

Movement_SS::Movement_SS(Protocol& protocol): ServerSerializer(protocol) {
    for (uint8_t action: {UP, DOWN, RIGHT, LEFT}) {
        actionDispatcher[action] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint16(dto.actor_id);
            this->protocol.send_uint16(dto.pos_x);
            this->protocol.send_uint16(dto.pos_y);
            this->protocol.send_uint16(dto.energy);
        };
    }
}

Map_SS::Map_SS(Protocol& protocol): ServerSerializer(protocol) {
    for (uint8_t action: {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        actionDispatcher[action] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint16(dto.hp);
            this->protocol.send_uint16(dto.energy);
            this->protocol.send_uint16(dto.gold);
            this->dto_codec.send_entities(dto.entities);
            this->dto_codec.send_items(dto.items);
        };
    }
}

Interact_SS::Interact_SS(Protocol& protocol): ServerSerializer(protocol) {
    actionDispatcher[BED] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(dto.hp);
        this->protocol.send_uint16(dto.energy);
        this->protocol.send_uint16(dto.gold);
        this->protocol.send_string(dto.message);
    };
}

Settings_SS::Settings_SS(Protocol& protocol): ServerSerializer(protocol) {
    for (uint8_t action: {SOUND_CONTROL, MUSIC_CONTROL}) {
        actionDispatcher[action] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint8(dto.status);
            this->protocol.send_uint8(dto.sub_action);
        };
    }

    actionDispatcher[MULTIPLAYER] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_string(dto.join_code);
    };

    actionDispatcher[EXIT_GAME] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
    };
}

Chat_SS::Chat_SS(Protocol& protocol): ServerSerializer(protocol) {
    actionDispatcher[CHAT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_string(dto.message); // mensaje de salida que tiene que imprimir el cliente
        this->protocol.send_uint8(dto.sub_action);
        switch (dto.sub_action) {// modo de mensaje (privado o publico)
        case PRIVATE_CHAT: {
            this->protocol.send_string(dto.sender_name); // a quien se le mando el mensaje, vacio si es publico
        }
        default:
            break;
        }
    };
}

ServerImpulse_SS::ServerImpulse_SS(Protocol& protocol): ServerSerializer(protocol) {
    actionDispatcher[TIME_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(dto.day);
        this->protocol.send_uint8(dto.hour);
        this->protocol.send_uint8(dto.minute);
    };

    actionDispatcher[STATS_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(dto.actor_id);
        this->protocol.send_uint16(dto.hp);
        this->protocol.send_uint16(dto.energy);
        this->protocol.send_uint8(dto.unconscious ? 1 : 0);
    };

    actionDispatcher[CHAT_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_string(dto.sender_name);
        this->protocol.send_string(dto.message);
    };

    actionDispatcher[ENTITY_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.sub_action); // con sub_action me refiero al tipo de entidad de la cual actualizamos su estado
        this->protocol.send_uint16(dto.target_id); // el id de esa entidad en particular
        this->protocol.send_uint16(dto.hp); // la vida de la entidad
        this->protocol.send_uint16(dto.pos_x);
        this->protocol.send_uint16(dto.pos_y);
    };
}

// PROVISORIO

DecreaseLife_SS::DecreaseLife_SS(Protocol& protocol): ServerSerializer(protocol) {
    actionDispatcher[DECREASE_HP_ACT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(dto.hp);
        this->protocol.send_uint8(dto.status);
    };
}
