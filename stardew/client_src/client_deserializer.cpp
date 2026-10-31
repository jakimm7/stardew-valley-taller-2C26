#include "client_deserializer.h"

#include <string>
#include <utility>
#include <vector>

#include "../common_src/protocol_constants.h"

using namespace Protocol_constants;

ClientDeserializer::ClientDeserializer(Protocol& protocol): protocol(protocol) {}

std::vector<EntityDTO> ClientDeserializer::receive_entities() {
    uint16_t count = this->protocol.receive_uint16();
    std::vector<EntityDTO> entities(count);
    for (uint16_t i = 0; i < count; i++) {
        entities[i].entity_id = this->protocol.receive_uint16();
        entities[i].type = this->protocol.receive_uint8();
        entities[i].pos_x = this->protocol.receive_uint16();
        entities[i].pos_y = this->protocol.receive_uint16();
        entities[i].direction = this->protocol.receive_uint8();
        entities[i].state = this->protocol.receive_uint8();
        entities[i].hp = this->protocol.receive_uint8();
        entities[i].energy = this->protocol.receive_uint8();
    }
    return entities;
}

std::vector<InventorySlotDTO> ClientDeserializer::receive_items() {
    uint16_t count = this->protocol.receive_uint16();
    std::vector<InventorySlotDTO> items(count);
    for (uint16_t i = 0; i < count; i++) {
        items[i].item_id = this->protocol.receive_uint16();
        items[i].quantity = this->protocol.receive_uint8();
    }
    return items;
}

std::vector<SkinLayerDTO> ClientDeserializer::receive_skin() {
    std::vector<SkinLayerDTO> skin;
    skin.reserve(SKIN_LAYER_COUNT);
    for (uint8_t j = 0; j < SKIN_LAYER_COUNT; ++j) {
        uint8_t layer_id = this->protocol.receive_uint8();
        uint16_t custo_id = this->protocol.receive_uint16();
        skin.push_back(SkinLayerDTO{
            .layer_id = layer_id,
            .custo_id = custo_id
        });
    }
    return skin;
}

ServerResponseDTO ClientDeserializer::deserialize() {
    uint8_t action_id = this->protocol.receive_uint8();
    return this->actionDispatcher.at(action_id)();
}

SesionAdmin_CD::SesionAdmin_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t action: {CREATE_GAME, JOIN_GAME, LOAD_GAME}) {
        this->actionDispatcher[action] = [this, action]() {
            uint8_t status = this->protocol.receive_uint8();
            uint16_t game_id = this->protocol.receive_uint16();
            uint16_t player_id = this->protocol.receive_uint16();
            uint8_t map_id = this->protocol.receive_uint8();
            std::string message = this->protocol.receive_string();
            return ServerResponseDTO{.domain = SESSION_ADMIN,
                                     .action = action,
                                     .status = status,
                                     .target_id = game_id,
                                     .actor_id = player_id,
                                     .map_id = map_id,
                                     .message = std::move(message)};
        };
    }
    this->actionDispatcher[LIST_MAPS] = [this]() {
        uint16_t count = this->protocol.receive_uint16();
        std::vector<MapInfoDTO> maps(count);
        for (uint16_t i = 0; i < count; i++) {
            maps[i].map_id = this->protocol.receive_uint8();
            maps[i].name = this->protocol.receive_string();
        }
        return ServerResponseDTO{
                .domain = SESSION_ADMIN, .action = LIST_MAPS, .maps = std::move(maps)};
    };

    this->actionDispatcher[LIST_GAMES] = [this]() {
        uint16_t count = this->protocol.receive_uint16();
        std::vector<GameInfoDTO> games(count);
        for (uint16_t i = 0; i < count; i++) {
            games[i].game_id = this->protocol.receive_uint16();
            games[i].game_name = this->protocol.receive_string();
            games[i].players_count = this->protocol.receive_uint8();
            games[i].char_name = this->protocol.receive_string();
            games[i].skin = receive_skin();
            games[i].is_multiplayer = this->protocol.receive_uint8();
        }
        return ServerResponseDTO{
                .domain = SESSION_ADMIN, .action = LIST_GAMES, .games = std::move(games)};
    };
}

Movement_CD::Movement_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t dir: {UP, DOWN, LEFT, RIGHT}) {
        this->actionDispatcher[dir] = [this, dir]() {
            uint16_t actor_id = this->protocol.receive_uint16();
            uint16_t pos_x = this->protocol.receive_uint16();
            uint16_t pos_y = this->protocol.receive_uint16();
            uint16_t energy = this->protocol.receive_uint16();
            return ServerResponseDTO{.domain = MOVEMENT,
                                     .action = dir,
                                     .actor_id = actor_id,
                                     .pos_x = pos_x,
                                     .pos_y = pos_y,
                                     .energy = energy};
        };
    }
}

Map_CD::Map_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t place: {FARM, COMMUNITY_CENTER, MARKET, CAVE, HOME}) {
        this->actionDispatcher[place] = [this, place]() {
            uint16_t hp = this->protocol.receive_uint16();
            uint16_t energy = this->protocol.receive_uint16();
            uint16_t gold = this->protocol.receive_uint16();
            auto entities = this->receive_entities();
            auto items = this->receive_items();
            return ServerResponseDTO{.domain = MAP,
                                     .action = place,
                                     .hp = hp,
                                     .energy = energy,
                                     .gold = gold,
                                     .entities = std::move(entities),
                                     .items = std::move(items)};
        };
    }
}

Interact_CD::Interact_CD(Protocol& protocol): ClientDeserializer(protocol) {
    this->actionDispatcher[PLAYER] = [this]() {
        uint8_t status = this->protocol.receive_uint8();
        uint8_t sub_action = this->protocol.receive_uint8();
        uint16_t target_id = this->protocol.receive_uint16();
        std::string msg = this->protocol.receive_string();
        auto items = this->receive_items();
        return ServerResponseDTO{.domain = INTERACT,
                                 .action = PLAYER,
                                 .status = status,
                                 .sub_action = sub_action,
                                 .target_id = target_id,
                                 .message = std::move(msg),
                                 .items = std::move(items)};
    };

    this->actionDispatcher[CHEST] = [this]() {
        uint8_t status = this->protocol.receive_uint8();
        uint8_t sub_action = this->protocol.receive_uint8();
        uint16_t chest_id = this->protocol.receive_uint16();
        auto items = this->receive_items();
        return ServerResponseDTO{.domain = INTERACT,
                                 .action = CHEST,
                                 .status = status,
                                 .sub_action = sub_action,
                                 .target_id = chest_id,
                                 .items = std::move(items)};
    };

    this->actionDispatcher[MERCHANT] = [this]() {
        uint16_t merchant_id = this->protocol.receive_uint16();
        std::string name = this->protocol.receive_string();
        std::string msg = this->protocol.receive_string();
        return ServerResponseDTO{.domain = INTERACT,
                                 .action = MERCHANT,
                                 .target_id = merchant_id,
                                 .sender_name = std::move(name),
                                 .message = std::move(msg)};
    };

    this->actionDispatcher[MONSTER] = [this]() {
        uint16_t monster_id = this->protocol.receive_uint16();
        uint16_t hp = this->protocol.receive_uint16();
        uint16_t energy = this->protocol.receive_uint16();
        auto entities = this->receive_entities();
        return ServerResponseDTO{.domain = INTERACT,
                                 .action = MONSTER,
                                 .target_id = monster_id,
                                 .hp = hp,
                                 .energy = energy,
                                 .entities = std::move(entities)};
    };

    for (uint8_t entity: {CROP, PARCEL, COW, MINE}) {
        this->actionDispatcher[entity] = [this, entity]() {
            uint8_t status = this->protocol.receive_uint8();
            uint8_t sub_action = this->protocol.receive_uint8();
            uint16_t target_id = this->protocol.receive_uint16();
            uint16_t energy = this->protocol.receive_uint16();
            auto items = this->receive_items();
            return ServerResponseDTO{.domain = INTERACT,
                                     .action = entity,
                                     .status = status,
                                     .sub_action = sub_action,
                                     .target_id = target_id,
                                     .energy = energy,
                                     .items = std::move(items)};
        };
    }

    this->actionDispatcher[INVENTORY] = [this]() {
        uint8_t status = this->protocol.receive_uint8();
        uint8_t sub_action = this->protocol.receive_uint8();
        uint16_t object_id = this->protocol.receive_uint16();
        uint16_t pos_x = 0;
        uint16_t pos_y = 0;
        if (sub_action == FURNITURE) {
            pos_x = this->protocol.receive_uint16();
            pos_y = this->protocol.receive_uint16();
        }
        auto items = this->receive_items();
        return ServerResponseDTO{.domain = INTERACT,
                                 .action = INVENTORY,
                                 .status = status,
                                 .sub_action = sub_action,
                                 .target_id = object_id,
                                 .pos_x = pos_x,
                                 .pos_y = pos_y,
                                 .items = std::move(items)};
    };

    this->actionDispatcher[BED] = [this]() {
        uint16_t hp = this->protocol.receive_uint16();
        uint16_t energy = this->protocol.receive_uint16();
        uint16_t gold = this->protocol.receive_uint16();
        std::string msg = this->protocol.receive_string();
        return ServerResponseDTO{.domain = INTERACT,
                                 .action = BED,
                                 .hp = hp,
                                 .energy = energy,
                                 .gold = gold,
                                 .message = std::move(msg)};
    };
}

Chat_CD::Chat_CD(Protocol& protocol): ClientDeserializer(protocol) {
    this->actionDispatcher[MERCHANT_CHAT] = [this]() {
        uint8_t status = this->protocol.receive_uint8();
        uint16_t merchant_id = this->protocol.receive_uint16();
        uint16_t gold = this->protocol.receive_uint16();
        std::string msg = this->protocol.receive_string();
        auto items = this->receive_items();
        return ServerResponseDTO{.domain = CHAT,
                                 .action = MERCHANT_CHAT,
                                 .status = status,
                                 .target_id = merchant_id,
                                 .gold = gold,
                                 .message = std::move(msg),
                                 .items = std::move(items)};
    };

    this->actionDispatcher[PLAYER_CHAT] = [this]() {
        uint8_t mode = this->protocol.receive_uint8();
        uint16_t target_id = this->protocol.receive_uint16();
        std::string sender = this->protocol.receive_string();
        std::string msg = this->protocol.receive_string();
        return ServerResponseDTO{.domain = CHAT,
                                 .action = PLAYER_CHAT,
                                 .sub_action = mode,
                                 .target_id = target_id,
                                 .sender_name = std::move(sender),
                                 .message = std::move(msg)};
    };
}

Settings_CD::Settings_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t action: {SOUND_CONTROL, MUSIC_CONTROL}) {
        this->actionDispatcher[action] = [this, action]() {
            uint8_t status = this->protocol.receive_uint8();
            uint8_t sub_action = this->protocol.receive_uint8();
            return ServerResponseDTO{.domain = SETTINGS,
                                     .action = action,
                                     .status = status,
                                     .sub_action = sub_action};
        };
    }
    this->actionDispatcher[MULTIPLAYER] = [this]() {
        uint8_t status = this->protocol.receive_uint8();
        std::string code = this->protocol.receive_string();
        return ServerResponseDTO{.domain = SETTINGS,
                                 .action = MULTIPLAYER,
                                 .status = status,
                                 .join_code = std::move(code)};
    };
    this->actionDispatcher[EXIT_GAME] = [this]() {
        uint8_t status = this->protocol.receive_uint8();
        return ServerResponseDTO{.domain = SETTINGS, .action = EXIT_GAME, .status = status};
    };
}

DecreaseLife_CD::DecreaseLife_CD(Protocol& protocol): ClientDeserializer(protocol) {
    this->actionDispatcher[DECREASE_HP_ACT] = [this]() {
        uint16_t hp = this->protocol.receive_uint16();
        uint8_t status = this->protocol.receive_uint8();
        return ServerResponseDTO{
                .domain = DECREASE_HP, .action = DECREASE_HP_ACT, .status = status, .hp = hp};
    };
}

ServerImpulse_CD::ServerImpulse_CD(Protocol& protocol)
    : ClientDeserializer(protocol) {
    this->actionDispatcher[TIME_UPDATE] = [this]() {
        uint16_t day = this->protocol.receive_uint16();
        uint8_t hour = this->protocol.receive_uint8();
        uint8_t minute = this->protocol.receive_uint8();
        return ServerResponseDTO{.domain = SERVER_IMPULSE,
                                 .action = TIME_UPDATE,
                                 .day = day,
                                 .hour = hour,
                                 .minute = minute};
    };

    this->actionDispatcher[STATS_UPDATE] = [this]() {
        uint16_t actor_id = this->protocol.receive_uint16();
        uint16_t hp = this->protocol.receive_uint16();
        uint16_t energy = this->protocol.receive_uint16();
        bool unconscious = this->protocol.receive_uint8();
        return ServerResponseDTO{.domain = SERVER_IMPULSE,
                                 .action = STATS_UPDATE,
                                 .actor_id = actor_id,
                                 .hp = hp,
                                 .energy = energy,
                                 .unconscious = unconscious};
    };
}
