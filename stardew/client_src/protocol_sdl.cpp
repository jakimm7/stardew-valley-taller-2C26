//
// Created by lorenzopuchetta on 21/10/26.
//

#include "protocol_sdl.h"

#include "../common_src/dtos.h"
#include "../common_src/protocol_constants.h"

ProtocoloSdl::ProtocoloSdl(Socket& socket) : skt(socket), protocol(skt) {}

void ProtocoloSdl::send_movement(uint8_t direction) {
    protocol.send_uint8(MOVEMENT);
    protocol.send_uint8(direction);
}

std::optional<std::vector<EntityDTO>> ProtocoloSdl::receive_world_state() {
    try {
        uint8_t domain = protocol.receive_uint8();
        uint8_t action = protocol.receive_uint8();

        if (domain != MAP || action != UPDATE_WORLD) {
            return std::nullopt;
        }

        uint16_t entity_count = protocol.receive.uint16();
        std::vector<EntityDTO> entities(entity_count);

        for (uint16_t  i = 0; i < entity_count; i++) {
            entities[i].id = protocol.receive.uint32();
            entities[i].x = protocol.receive.uint16();
            entities[i].y = protocol.recive_uint16();
            entities[i].facing_left = (protocol.receive_uint8() == 1);
        }
        return entities;
    } catch (const std::exception& e) {
        return std::nullopt;
    }
}
