//
// Created by lorenzopuchetta on 23/10/26.
//

#include "../server_serializer.h"
#include <stdexcept>
#include <string>
#include <vector>

#include "../../common_src/protocol_constants.h"

ServerSerializer::ServerSerializer(Protocol& protocol) : protocol(protocol){}

void ServerSerializer::serialize(const ServerResponseDTO& dto) {
    switch (dto.domain) {
        case SESION_ADMIN:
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
        default:
            throw std::invalid_argument("Dominio de respuesta no soportada");
    }
}

void ServerSerializer::send_header(const ServerResponseDTO& dto) {
    protocol.send_uint8(dto.domain);
    protocol.send_uint8(dto.action);
}

void ServerSerializer::send_entities(const std::vector<EntityDTO>& entities) {
    protocol.send_uint16(static_cast<uint16_t>(entities.size()));
    for (const auto& entity : entities) {
        protocol.send_uint16(entity.id);
        protocol.send_uint8(entity.type);
        protocol.send_uint16(entity.pos_x);
        protocol.send_uint16(entity.pos_y);
        protocol.send_uint8(entity.direction);
        protocol.send_uint8(entity.state);
    }
}

void ServerSerializer::send_items(const std::vector<InventoryItemDTO>& items) {
    protocol.send_uint16(static_cast<uint16_t>(items.size()));
    for (const auto& item : items) {
        protocol.send_uint16(item.id);
        protocol.send_uint8(item.quantity);
    }
}

void ServerSerializer::serialize_session(const ServerResponseDTO& dto) {
    switch (dto.action) {
        case CREATE_GAME:
        case JOIN_GAME:
        case LOAD_GAME:
            send_header(dto);
            protocol.send_uint8(dto.status);
            protocol.send_uint16(dto.target_id);
            protocol.send_uint16(dto.actor_id);
            protocol.send_uint8(dto.map_id);
            protocol.send_string(dto.message);
            break;
        case LIST_MAPS:
            send_header(dto);
            protocol.send_uint16(static_cast<uint16_t>(dto.maps.size()));
            for (const auto& map : dto.maps) {
                protocol.send_uint8(map.map_id);
                protocol.send_string(map.name);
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
            send_header(dto);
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
            send_header(dto);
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
        case MULTIPLAYER:
            send_header(dto);
            protocol.send_uint8(dto.status);
            protocol.send_string(dto.join_code);
            break;
        default:
            throw std::invalid_argument("Acción de settings no soportada");
    }
}
