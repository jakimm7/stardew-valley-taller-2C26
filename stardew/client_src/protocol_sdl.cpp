#include "protocol_sdl.h"

#include "../common_src/dtos.h"
#include "../common_src/protocol_constants.h"

ProtocolSdl::ProtocolSdl(Socket&& socket) : protocol(std::move(socket)) {}

uint16_t ProtocolSdl::receive_player_id() { return protocol.receive_uint16(); }

void ProtocolSdl::send_movement(uint8_t direction) {
  protocol.send_uint8(Protocol_constants::MOVEMENT);
  protocol.send_uint8(direction);
}

std::optional<std::vector<EntityDTO>> ProtocolSdl::receive_world_state() {
  try {
    uint8_t domain = protocol.receive_uint8();
    uint8_t action = protocol.receive_uint8();

    if (domain != Protocol_constants::MAP ||
        action != Protocol_constants::UPDATE_WORLD) {
      return std::nullopt;
    }

    uint16_t entity_count = protocol.receive_uint16();
    std::vector<EntityDTO> entities(entity_count);

    for (uint16_t i = 0; i < entity_count; i++) {
      entities[i].id = protocol.receive_uint16();
      entities[i].x = protocol.receive_uint16();
      entities[i].y = protocol.receive_uint16();
      entities[i].facing_left = (protocol.receive_uint8() == 1);
    }
    return entities;
  } catch (const std::exception& e) {
    return std::nullopt;
  }
}

void ProtocolSdl::shutdown() { protocol.shutdown(); }
