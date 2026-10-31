#include "server_serializer.h"

#include <stdexcept>
#include <string>
#include <vector>

#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;

ServerSerializer::ServerSerializer(Protocol& protocol): protocol(protocol) {}

void ServerSerializer::serialize(const ServerResponseDTO& dto) {
    switch (dto.domain) {
        case SESSION_ADMIN:
            serialize_session(dto);
            break;
        case MOVEMENT:
            serialize_movement(dto);
            break;
        case MAP:
            serialize_map(dto);
            break;
        case SETTINGS:
            serialize_settings(dto);
            break;
        case DECREASE_HP:
            serialize_action(dto);
            break;
        case SERVER_IMPULSE:
            serialize_server_impulse(dto);
            break;
        // TODO: INTERACT y CHAT
        default:
            throw std::invalid_argument("Dominio de respuesta no soportada");
    }
}

void ServerSerializer::serialize_server_impulse(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case TIME_UPDATE:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.day);
            protocol.send_string(dto.day_string);
            protocol.send_uint8(dto.hour);
            protocol.send_uint8(dto.minute);
            break;
        case STATS_UPDATE:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.actor_id);
            protocol.send_uint16(dto.hp);
            protocol.send_uint16(dto.energy);
            protocol.send_uint8(dto.unconscious ? 1 : 0);
            break;
        default:
            throw std::invalid_argument("Accion de impulso no soportada");
    }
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

void ServerSerializer::serialize_session(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case CREATE_GAME:
        case JOIN_GAME:
        case LOAD_GAME:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_uint16(dto.target_id);
            protocol.send_uint16(dto.actor_id);
            protocol.send_uint8(dto.map_id);
            protocol.send_string(dto.message);
            break;
        case LIST_MAPS:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(static_cast<uint16_t>(dto.maps.size()));
            for (const auto& map: dto.maps) {
                protocol.send_uint8(map.map_id);
                protocol.send_string(map.name);
            }
            break;
        case LIST_GAMES:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(static_cast<uint16_t>(dto.games.size()));
            for (const auto& game: dto.games) {
                protocol.send_uint16(game.game_id);
                protocol.send_string(game.game_name);
                protocol.send_uint8(game.players_count);
                protocol.send_string(game.char_name);
                protocol.send_uint8(game.skin_id);
                protocol.send_uint8(game.is_multiplayer ? 1 : 0);
            }
            break;
        case CUSTOMIZE:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            break;
        default:
            throw std::invalid_argument("Acción de sesion no soportada");
    }
}

void ServerSerializer::serialize_movement(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case UP:
        case DOWN:
        case LEFT:
        case RIGHT:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.actor_id);
            protocol.send_uint16(dto.pos_x);
            protocol.send_uint16(dto.pos_y);
            protocol.send_uint16(dto.energy);
            break;
        default:
            throw std::invalid_argument("Direccion no soportada");
    }
}

void ServerSerializer::serialize_map(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case FARM:
        case COMMUNITY_CENTER:
        case MARKET:
        case CAVE:
        case HOME:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.hp);
            protocol.send_uint16(dto.energy);
            protocol.send_uint16(dto.gold);
            send_entities(dto.entities);
            send_items(dto.items);
            break;
        default:
            throw std::invalid_argument("Zona no soportada");
    }
}

void ServerSerializer::serialize_settings(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case SOUND_CONTROL:
        case MUSIC_CONTROL:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_uint8(dto.sub_action);
            break;
        case MULTIPLAYER:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_string(dto.join_code);
            break;
        case EXIT_GAME:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            break;
        default:
            throw std::invalid_argument("Acción de settings no soportada");
    }
}

// PROVISORIO

void ServerSerializer::serialize_action(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case DECREASE_HP_ACT:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.hp);
            protocol.send_uint8(dto.status);
            break;
        default:
            throw std::invalid_argument("ERROR");
    }
}
