#include "server_serializer.h"

#include <vector>

#include "../../common_src/map_types.h"
#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

ServerSerializer::ServerSerializer(Protocol& protocol): protocol(protocol), dto_codec(protocol) {}

void ServerSerializer::serialize(const ServerResponseDTO& dto) {
    auto it = actionDispatcher.find(dto.action);
    if (it == actionDispatcher.end())
        throw ProtocolError::unknown_action(dto.domain, dto.action);
    protocol.send_uint8(dto.action);
    it->second(dto);
}

SessionAdmin_SS::SessionAdmin_SS(Protocol& protocol): ServerSerializer(protocol) {
    for (uint8_t action: {CREATE_GAME, JOIN_GAME, LOAD_GAME}) {
        actionDispatcher[action] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint8(dto.status);
            this->protocol.send_uint16(dto.actor_id);  // player_id
            this->protocol.send_string(dto.message);
            this->dto_codec.send_skin(dto.skin);
            this->protocol.send_long_string(dto.map_data);
        };
    }

    actionDispatcher[LIST_MAPS] = [this](const ServerResponseDTO& dto) {
        this->dto_codec.send_maps(dto.maps);
    };

    actionDispatcher[LIST_GAMES] = [this](const ServerResponseDTO& dto) {
        this->dto_codec.send_games(dto.games);
    };
}

Movement_SS::Movement_SS(Protocol& protocol): ServerSerializer(protocol) {
    for (uint8_t action: {UP, DOWN, RIGHT, LEFT}) {
        actionDispatcher[action] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint8(dto.status);
            this->protocol.send_uint16(dto.pos_x);
            this->protocol.send_uint16(dto.pos_y);
            this->protocol.send_uint16(dto.energy);
        };
    }
}

Map_SS::Map_SS(Protocol& protocol): ServerSerializer(protocol) {
    for (int zone = 0; zone < MAX_ZONES; zone++) {
        actionDispatcher[static_cast<uint8_t>(zone)] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint16(dto.hp);
            this->protocol.send_uint16(dto.energy);
            this->protocol.send_uint16(dto.gold);
            this->dto_codec.send_entities(dto.entities, true);
            this->dto_codec.send_items(dto.items);
        };
    }
}

Interact_SS::Interact_SS(Protocol& protocol): ServerSerializer(protocol) {
    actionDispatcher[MERCHANT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(dto.target_id);
        this->protocol.send_string(dto.sender_name);
        this->protocol.send_string(dto.message);
    };

    // Respuesta a quien ofrece, acepta o rechaza un regalo
    actionDispatcher[PLAYER] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);  // GIFT_OFFER/ACCEPT/REJECT
        this->protocol.send_uint16(dto.target_id);  // el otro jugador del regalo
        this->dto_codec.send_items(dto.items);      // inventario actualizado
        this->protocol.send_string(dto.message);
    };

    actionDispatcher[INVENTORY] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);  // OBJECT o FURNITURE
        this->protocol.send_uint16(dto.target_id);  // SLOT del inventario
        if (dto.sub_action == FURNITURE) {
            this->protocol.send_uint16(dto.pos_x);
            this->protocol.send_uint16(dto.pos_y);
        }
        this->dto_codec.send_items(dto.items);
        this->protocol.send_string(dto.message);
    };

    actionDispatcher[CHEST] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);    // CHEST_OPEN/STORE/TAKE
        this->protocol.send_uint16(dto.target_id);    // CHEST_ID
        this->dto_codec.send_items(dto.chest_items);  // contenido del cofre
        this->dto_codec.send_items(dto.items);        // inventario del jugador
        this->protocol.send_string(dto.message);
    };

    for (uint8_t action: {BED, WARP}) {
        actionDispatcher[action] = [this](const ServerResponseDTO& dto) {
            this->protocol.send_uint8(dto.status);
            this->protocol.send_string(dto.message);
        };
    }

    actionDispatcher[LOOT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);
        this->protocol.send_uint16(dto.target_id);  // LOOT_ID
        this->dto_codec.send_items(dto.items);      // inventario actualizado
    };

    actionDispatcher[DECORATION] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);
        this->protocol.send_uint16(dto.target_id);
        this->dto_codec.send_items(dto.items);
        this->protocol.send_string(dto.message);
    };

    actionDispatcher[COMMUNITY_CENTER] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);
        this->protocol.send_uint16(dto.gold);
        this->dto_codec.send_items(dto.items);
        this->protocol.send_string(dto.message);
        this->dto_codec.send_bundles(dto.bundles);
    };
}

Chat_SS::Chat_SS(Protocol& protocol): ServerSerializer(protocol) {
    // Respuesta al remitente sobre su propio mensaje: se entrego (OK) o fue rechazado (ERROR).
    actionDispatcher[PLAYER_CHAT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);      // OK o ERROR
        this->protocol.send_uint8(dto.sub_action);  // modo: PUBLIC_CHAT o PRIVATE_CHAT
        this->protocol.send_uint16(dto.actor_id);   // remitente para distinguir el POV local
        this->protocol.send_string(
                dto.receiver_name);               // destinatario del privado; vacio si es publico
        this->protocol.send_string(dto.message);  // su mensaje (OK) o el texto del error (ERROR)
    };

    actionDispatcher[MERCHANT_CHAT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);
        this->protocol.send_uint16(dto.target_id);
        this->protocol.send_uint16(dto.gold);
        this->protocol.send_string(dto.message);
        this->dto_codec.send_items(dto.items);
        this->dto_codec.send_catalog(dto.catalog);
    };
}

Settings_SS::Settings_SS(Protocol& protocol): ServerSerializer(protocol) {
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
        this->protocol.send_uint16(dto.gold);
        this->protocol.send_uint8(dto.unconscious ? 1 : 0);
    };

    // Mensaje que le escribieron al jugador (publico o privado).
    actionDispatcher[CHAT_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.sub_action);    // modo: PUBLIC_CHAT o PRIVATE_CHAT
        this->protocol.send_uint16(dto.actor_id);     // id del remitente
        this->protocol.send_string(dto.sender_name);  // quien lo escribio
        this->protocol.send_string(dto.message);
    };

    actionDispatcher[ENTITY_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->dto_codec.send_entities(dto.entities, false);
    };

    actionDispatcher[LOOT_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->dto_codec.send_loot(dto.loot);  // todo el loot de la zona
    };

    actionDispatcher[PLAYERS_LOCATION] = [this](const ServerResponseDTO& dto) {
        this->dto_codec.send_locations(dto.locations);
    };

    actionDispatcher[INVENTORY_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->dto_codec.send_items(dto.items);
    };

    actionDispatcher[CENTER_COMPLETED] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_string(dto.message);
        this->dto_codec.send_bundles(dto.bundles);
        this->protocol.send_uint8(dto.multiplayer ? 1 : 0);
        this->protocol.send_uint16(dto.day);
        this->protocol.send_uint16(static_cast<uint16_t>(dto.participants.size()));
        for (const auto& name: dto.participants) this->protocol.send_string(name);
    };

    actionDispatcher[HINT_UPDATE] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.sub_action);
    };

    // A quien recibe: alguien le ofrece un regalo (para mostrar aceptar/rechazar)
    actionDispatcher[GIFT_OFFERED] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint16(dto.actor_id);     // quien regala: target_id al responder
        this->protocol.send_string(dto.sender_name);  // su nombre
        this->dto_codec.send_items(dto.items);        // el item ofrecido (un solo slot)
        this->protocol.send_string(dto.message);
    };

    // Al otro jugador de un regalo: como termino (aceptado, rechazado, vencido o cancelado)
    actionDispatcher[GIFT_RESULT] = [this](const ServerResponseDTO& dto) {
        this->protocol.send_uint8(dto.status);
        this->protocol.send_uint8(dto.sub_action);    // GIFT_ACCEPT/REJECT/EXPIRED/CANCELLED
        this->protocol.send_string(dto.sender_name);  // el otro jugador
        this->dto_codec.send_items(dto.items);        // inventario actualizado
        this->protocol.send_string(dto.message);
    };
}
