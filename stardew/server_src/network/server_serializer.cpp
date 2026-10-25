#include "server_serializer.h"
#include <stdexcept>
#include <string>
#include <vector>

#include "../../common_src/protocol_constants.h"
using namespace Protocol_constants;

ServerSerializer::ServerSerializer(Protocol& protocol) : protocol(protocol){}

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
        case INTERACT:
            serialize_interact(dto);
            break;
        case CHAT:
            serialize_chat(dto);
            break;
        case SETTINGS:
            serialize_settings(dto);
            break;
        default:
            throw std::invalid_argument("Dominio de respuesta no soportada");
    }
}

void ServerSerializer::send_entities(const std::vector<EntityDTO>& entities) {
    protocol.send_uint16(static_cast<uint16_t>(entities.size()));
    for (const auto& entity : entities) {
        protocol.send_uint16(entity.entity_id);
        protocol.send_uint8(entity.type);
        protocol.send_uint16(entity.pos_x);
        protocol.send_uint16(entity.pos_y);
        protocol.send_uint8(entity.direction);
        protocol.send_uint8(entity.state);
    }
}

void ServerSerializer::send_items(const std::vector<InventorySlotDTO>& items) {
    protocol.send_uint16(static_cast<uint16_t>(items.size()));
    for (const auto& item : items) {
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
            for (const auto& map : dto.maps) {
                protocol.send_uint8(map.map_id);
                protocol.send_string(map.name);
            }
            break;
        case LIST_GAMES:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(static_cast<uint16_t>(dto.games.size()));
            for (const auto& game : dto.games) {
                protocol.send_uint16(game.game_id);
                protocol.send_string(game.game_name);
                protocol.send_uint8(game.players_count);
            }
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

void ServerSerializer::serialize_interact(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case PLAYER:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_uint8(dto.sub_action);
            protocol.send_uint16(dto.target_id);
            protocol.send_string(dto.message);
            send_items(dto.items);
            break;
        case CHEST:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_uint8(dto.sub_action);
            protocol.send_uint16(dto.target_id);
            send_items(dto.items);
            break;
        case MERCHANT:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.target_id);
            protocol.send_string(dto.sender_name);
            protocol.send_string(dto.message);
            break;
        case MONSTER:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.target_id);
            protocol.send_uint16(dto.hp);
            protocol.send_uint16(dto.energy);
            send_entities(dto.entities);
            break;
        case CROP:
        case PARCEL:
        case COW:
        case MINE:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_uint8(dto.sub_action);
            protocol.send_uint16(dto.target_id);
            protocol.send_uint16(dto.energy);
            send_items(dto.items);
            break;
        case INVENTORY:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_uint8(dto.sub_action);
            protocol.send_uint16(dto.target_id);
            if (dto.sub_action == FURNITURE) {
                protocol.send_uint16(dto.pos_x);
                protocol.send_uint16(dto.pos_y);
            }
            send_items(dto.items);
            break;
        case BED:
            protocol.send_uint8(dto.action);
            protocol.send_uint16(dto.hp);
            protocol.send_uint16(dto.energy);
            protocol.send_uint16(dto.gold);
            protocol.send_string(dto.message);
            break;
        default:
            throw std::invalid_argument("Interacción no soportada");
    }
}

void ServerSerializer::serialize_chat(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case MERCHANT_CHAT:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.status);
            protocol.send_uint16(dto.target_id);
            protocol.send_uint16(dto.gold);
            protocol.send_string(dto.message);
            send_items(dto.items);
            break;
        case PLAYER_CHAT:
            protocol.send_uint8(dto.action);
            protocol.send_uint8(dto.sub_action);
            protocol.send_uint16(dto.target_id);
            protocol.send_string(dto.sender_name);
            protocol.send_string(dto.message);
            break;
        default:
            throw std::invalid_argument("Acción de chat no soportada");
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
