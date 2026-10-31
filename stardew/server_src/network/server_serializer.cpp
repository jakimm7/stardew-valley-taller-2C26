#include "server_serializer.h"

#include <vector>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

ServerSerializer::ServerSerializer(Protocol& protocol): protocol(protocol) {}

void ServerSerializer::serialize(const ServerResponseDTO& dto) {
    protocol.send_uint8(dto.action);
    actionDispatcher.at(dto.action)(dto);
}

void ServerSerializer::send_entities(const std::vector<EntityDTO>& entities) {
    protocol.send_uint16(static_cast<uint16_t>(entities.size()));
    for (const auto& entity: entities) {
        protocol.send_uint16(entity.entity_id);
        protocol.send_uint8(entity.type);
        protocol.send_uint16(entity.pos_x);
        protocol.send_uint16(entity.pos_y);
        protocol.send_uint8(entity.direction);
        protocol.send_uint8(entity.state);
        protocol.send_uint8(entity.hp);
        protocol.send_uint8(entity.energy);
    }
}

void ServerSerializer::send_items(const std::vector<InventorySlotDTO>& items) {
    protocol.send_uint16(static_cast<uint16_t>(items.size()));
    for (const auto& item: items) {
        protocol.send_uint16(item.item_id);
        protocol.send_uint8(item.quantity);
    }
}

void ServerSerializer::send_skin(const std::vector<SkinLayerDTO>& skin) {
    for (uint8_t i = 0; i < SKIN_LAYER_COUNT; i++) {
        uint8_t layer_id = (i < skin.size()) ? skin[i].layer_id : i;
        uint16_t custo_id = (i < skin.size()) ? skin[i].custo_id : 0;
        protocol.send_uint8(layer_id);
        protocol.send_uint16(custo_id);
    }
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
            send_skin(game.skin);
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
            send_entities(dto.entities);
            send_items(dto.items);
        };
    }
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
}

// PROVISORIO

DecreaseLife_SS::DecreaseLife_SS(Protocol& protocol): ServerSerializer(protocol) {
    actionDispatcher[DECREASE_HP_ACT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(dto.hp);
        this->protocol.send_uint8(dto.status);
    };
}
