#include "npc.h"

#include <cstdlib>
#include <utility>

#include "../../../common_src/protocol_constants.h"

using namespace Protocol_constants;

NPC::NPC(uint16_t id, const std::string& name, uint16_t x, uint16_t y, const std::string& greeting,
         std::vector<std::string> commands):
        id(id), name(name), pos_x(x), pos_y(y), greeting(greeting), commands(std::move(commands)) {}

bool NPC::is_near(uint16_t px, uint16_t py, uint16_t range) const {
    return std::abs(px - pos_x) <= range && std::abs(py - pos_y) <= range;
}

EntityDTO NPC::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = this->id;
    ent.type = ENTITY_TYPE_NPC;
    ent.pos_x = this->pos_x;
    ent.pos_y = this->pos_y;
    ent.direction = DOWN;
    ent.state = ENTITY_STATE_IDLE;
    return ent;
}

ServerResponseDTO NPC::build_greeting_dto() const {
    std::string message = greeting + " Comandos:";
    for (const std::string& command: commands) {
        message += " " + command;
    }

    ServerResponseDTO dto{};
    dto.domain = INTERACT;
    dto.action = MERCHANT;
    dto.target_id = id;
    dto.sender_name = name;
    dto.message = message;
    return dto;
}

ServerResponseDTO NPC::handle_command(Player& player, const std::string& command) {
    ServerResponseDTO dto{};
    dto.domain = CHAT;
    dto.action = MERCHANT_CHAT;
    dto.status = STATUS_ERROR;
    dto.target_id = id;
    dto.gold = player.get_gold();
    dto.items = player.get_inventory().to_dto();
    dto.message = "Comando no reconocido: /" + command;
    return dto;
}
