#include "client_deserializer.h"

#include <string>
#include <utility>
#include <vector>

#include "../../common_src/map_types.h"
#include "../../common_src/protocol_constants.h"
#include "../../common_src/protocol_error.h"

using namespace Protocol_constants;

ClientDeserializer::ClientDeserializer(Protocol& protocol):
        protocol(protocol), dto_codec(protocol) {}

ServerResponseDTO ClientDeserializer::deserialize(uint8_t domain) {
    uint8_t action_id = this->protocol.receive_uint8();
    auto it = actionDispatcher.find(action_id);
    if (it == actionDispatcher.end())
        throw ProtocolError::unknown_action(domain, action_id);
    return it->second();
}

SessionAdmin_CD::SessionAdmin_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t action: {CREATE_GAME, JOIN_GAME, LOAD_GAME}) {
        this->actionDispatcher[action] = [this, action]() {
            ServerResponseDTO responseDTO;
            responseDTO.domain = SESSION_ADMIN;
            responseDTO.action = action;
            responseDTO.status = this->protocol.receive_uint8();
            responseDTO.target_id = this->protocol.receive_uint16();  // game_id
            responseDTO.actor_id = this->protocol.receive_uint16();   // player_id
            responseDTO.map_id = this->protocol.receive_uint8();
            responseDTO.message = this->protocol.receive_string();
            responseDTO.skin = this->dto_codec.receive_skin();
            responseDTO.map_data = this->protocol.receive_long_string();
            return responseDTO;
        };
    }
    this->actionDispatcher[LIST_MAPS] = [this]() {
        return ServerResponseDTO{.domain = SESSION_ADMIN,
                                 .action = LIST_MAPS,
                                 .maps = this->dto_codec.receive_maps()};
    };

    this->actionDispatcher[LIST_GAMES] = [this]() {
        return ServerResponseDTO{.domain = SESSION_ADMIN,
                                 .action = LIST_GAMES,
                                 .games = this->dto_codec.receive_games()};
    };
}

Movement_CD::Movement_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (uint8_t dir: {UP, DOWN, LEFT, RIGHT}) {
        this->actionDispatcher[dir] = [this, dir]() {
            ServerResponseDTO responseDTO;
            responseDTO.domain = MOVEMENT;
            responseDTO.action = dir;
            responseDTO.status = this->protocol.receive_uint8();
            responseDTO.pos_x = this->protocol.receive_uint16();
            responseDTO.pos_y = this->protocol.receive_uint16();
            responseDTO.energy = this->protocol.receive_uint16();
            return responseDTO;
        };
    }
}

Map_CD::Map_CD(Protocol& protocol): ClientDeserializer(protocol) {
    for (int zone = 0; zone < MAX_ZONES; zone++) {
        const auto place = static_cast<uint8_t>(zone);
        this->actionDispatcher[place] = [this, place]() {
            ServerResponseDTO responseDTO;
            responseDTO.domain = MAP;
            responseDTO.action = place;
            responseDTO.hp = this->protocol.receive_uint16();
            responseDTO.energy = this->protocol.receive_uint16();
            responseDTO.gold = this->protocol.receive_uint16();
            responseDTO.entities = this->dto_codec.receive_entities(true);
            responseDTO.items = this->dto_codec.receive_items();
            return responseDTO;
        };
    }
}

Interact_CD::Interact_CD(Protocol& protocol): ClientDeserializer(protocol) {
    // Respuesta a este cliente por ofrecer, aceptar o rechazar un regalo
    this->actionDispatcher[PLAYER] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = INTERACT;
        responseDTO.action = PLAYER;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();  // GIFT_OFFER/ACCEPT/REJECT
        responseDTO.target_id = this->protocol.receive_uint16();  // el otro jugador
        responseDTO.items = this->dto_codec.receive_items();      // inventario actualizado
        responseDTO.message = this->protocol.receive_string();
        return responseDTO;
    };

    this->actionDispatcher[CHEST] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = INTERACT;
        responseDTO.action = CHEST;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();    // CHEST_OPEN/STORE/TAKE
        responseDTO.target_id = this->protocol.receive_uint16();    // CHEST_ID
        responseDTO.chest_items = this->dto_codec.receive_items();  // contenido del cofre
        responseDTO.items = this->dto_codec.receive_items();        // inventario del jugador
        responseDTO.message = this->protocol.receive_string();
        return responseDTO;
    };

    this->actionDispatcher[COMMUNITY_CENTER] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = INTERACT;
        responseDTO.action = COMMUNITY_CENTER;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();
        responseDTO.gold = this->protocol.receive_uint16();
        responseDTO.items = this->dto_codec.receive_items();
        responseDTO.message = this->protocol.receive_string();
        responseDTO.bundles = this->dto_codec.receive_bundles();
        return responseDTO;
    };

    this->actionDispatcher[DECORATION] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = INTERACT;
        responseDTO.action = DECORATION;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();
        responseDTO.target_id = this->protocol.receive_uint16();
        responseDTO.items = this->dto_codec.receive_items();
        responseDTO.message = this->protocol.receive_string();
        return responseDTO;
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

    this->actionDispatcher[INVENTORY] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = INTERACT;
        responseDTO.action = INVENTORY;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();
        responseDTO.target_id = this->protocol.receive_uint16();  // SLOT del inventario
        if (responseDTO.sub_action == FURNITURE) {
            responseDTO.pos_x = this->protocol.receive_uint16();
            responseDTO.pos_y = this->protocol.receive_uint16();
        }
        responseDTO.items = this->dto_codec.receive_items();
        responseDTO.message = this->protocol.receive_string();
        return responseDTO;
    };

    this->actionDispatcher[BED] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = INTERACT;
        responseDTO.action = BED;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.message = this->protocol.receive_string();
        return responseDTO;
    };

    this->actionDispatcher[LOOT] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = INTERACT;
        responseDTO.action = LOOT;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.target_id = this->protocol.receive_uint16();  // LOOT_ID
        responseDTO.items = this->dto_codec.receive_items();      // inventario actualizado
        return responseDTO;
    };
}

Chat_CD::Chat_CD(Protocol& protocol): ClientDeserializer(protocol) {
    this->actionDispatcher[MERCHANT_CHAT] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = CHAT;
        responseDTO.action = MERCHANT_CHAT;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();
        responseDTO.target_id = this->protocol.receive_uint16();  // MERCHANT_ID
        responseDTO.gold = this->protocol.receive_uint16();
        responseDTO.message = this->protocol.receive_string();
        responseDTO.items = this->dto_codec.receive_items();
        responseDTO.catalog = this->dto_codec.receive_catalog();
        return responseDTO;
    };

    // Respuesta sobre el mensaje que mando este cliente: se entrego (OK) o fue rechazado (ERROR).
    this->actionDispatcher[PLAYER_CHAT] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = CHAT;
        responseDTO.action = PLAYER_CHAT;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();      // CHAT_MODE
        responseDTO.actor_id = this->protocol.receive_uint16();       // remitente
        responseDTO.receiver_name = this->protocol.receive_string();  // vacio si es publico
        responseDTO.message = this->protocol.receive_string();        // su mensaje o el error
        return responseDTO;
    };
}

Settings_CD::Settings_CD(Protocol& protocol): ClientDeserializer(protocol) {
    this->actionDispatcher[MULTIPLAYER] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SETTINGS;
        responseDTO.action = MULTIPLAYER;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.join_code = this->protocol.receive_string();
        return responseDTO;
    };

    this->actionDispatcher[EXIT_GAME] = [this]() {
        uint8_t status = this->protocol.receive_uint8();
        return ServerResponseDTO{.domain = SETTINGS, .action = EXIT_GAME, .status = status};
    };
}

ServerImpulse_CD::ServerImpulse_CD(Protocol& protocol): ClientDeserializer(protocol) {
    this->actionDispatcher[TIME_UPDATE] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = TIME_UPDATE;
        responseDTO.day = this->protocol.receive_uint16();
        responseDTO.hour = this->protocol.receive_uint8();
        responseDTO.minute = this->protocol.receive_uint8();
        return responseDTO;
    };

    this->actionDispatcher[STATS_UPDATE] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = STATS_UPDATE;
        responseDTO.actor_id = this->protocol.receive_uint16();
        responseDTO.hp = this->protocol.receive_uint16();
        responseDTO.energy = this->protocol.receive_uint16();
        responseDTO.gold = this->protocol.receive_uint16();
        responseDTO.unconscious = this->protocol.receive_uint8() != 0;
        return responseDTO;
    };

    // Mensaje que le escribieron a este cliente (publico o privado).
    this->actionDispatcher[CHAT_UPDATE] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = CHAT_UPDATE;
        responseDTO.sub_action =
                this->protocol.receive_uint8();  // PUBLIC_CHAT o PRIVATE_CHAT (modo)
        responseDTO.actor_id = this->protocol.receive_uint16();     // id del remitente
        responseDTO.sender_name = this->protocol.receive_string();  // quien envio el mensaje
        responseDTO.message = this->protocol.receive_string();      // que mensaje
        return responseDTO;
    };

    this->actionDispatcher[ENTITY_UPDATE] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = ENTITY_UPDATE;
        responseDTO.entities = dto_codec.receive_entities(false);
        return responseDTO;
    };

    this->actionDispatcher[LOOT_UPDATE] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = LOOT_UPDATE;
        responseDTO.loot = this->dto_codec.receive_loot();  // todo el loot de la zona
        return responseDTO;
    };

    this->actionDispatcher[PLAYERS_LOCATION] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = PLAYERS_LOCATION;
        responseDTO.locations = this->dto_codec.receive_locations();
        return responseDTO;
    };

    this->actionDispatcher[INVENTORY_UPDATE] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = INVENTORY_UPDATE;
        responseDTO.items = this->dto_codec.receive_items();
        return responseDTO;
    };

    this->actionDispatcher[CENTER_COMPLETED] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = CENTER_COMPLETED;
        responseDTO.message = this->protocol.receive_string();
        responseDTO.bundles = this->dto_codec.receive_bundles();
        responseDTO.multiplayer = this->protocol.receive_uint8() != 0;
        responseDTO.day = this->protocol.receive_uint16();
        const uint16_t participant_count = this->protocol.receive_uint16();
        for (uint16_t index = 0; index < participant_count; ++index)
            responseDTO.participants.push_back(this->protocol.receive_string());
        return responseDTO;
    };

    this->actionDispatcher[HINT_UPDATE] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = HINT_UPDATE;
        responseDTO.sub_action = this->protocol.receive_uint8();
        return responseDTO;
    };

    // Alguien le ofrece un regalo a este cliente
    this->actionDispatcher[GIFT_OFFERED] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = GIFT_OFFERED;
        responseDTO.actor_id = this->protocol.receive_uint16();     // quien regala
        responseDTO.sender_name = this->protocol.receive_string();  // su nombre
        responseDTO.items = this->dto_codec.receive_items();        // el item ofrecido
        responseDTO.message = this->protocol.receive_string();
        return responseDTO;
    };

    // Como termino un regalo en el que participaba este cliente
    this->actionDispatcher[GIFT_RESULT] = [this]() {
        ServerResponseDTO responseDTO;
        responseDTO.domain = SERVER_IMPULSE;
        responseDTO.action = GIFT_RESULT;
        responseDTO.status = this->protocol.receive_uint8();
        responseDTO.sub_action = this->protocol.receive_uint8();  // ACCEPT/REJECT/EXPIRED/CANCELLED
        responseDTO.sender_name = this->protocol.receive_string();  // el otro jugador
        responseDTO.items = this->dto_codec.receive_items();        // inventario actualizado
        responseDTO.message = this->protocol.receive_string();
        return responseDTO;
    };
}
