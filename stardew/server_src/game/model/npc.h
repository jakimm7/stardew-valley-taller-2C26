#ifndef __NPC_H__
#define __NPC_H__

#include <cstdint>
#include <string>
#include <vector>

#include "../../../common_src/dtos.h"
#include "../player.h"

class NPC {
private:
    uint16_t id;
    std::string name;
    uint16_t pos_x;
    uint16_t pos_y;
    std::string greeting;
    std::vector<std::string> commands;

public:
    NPC(uint16_t id, const std::string& name, uint16_t x, uint16_t y, const std::string& greeting,
        std::vector<std::string> commands);
    virtual ~NPC() = default;

    uint16_t get_id() const { return id; }
    bool is_near(uint16_t px, uint16_t py, uint16_t range) const;

    EntityDTO to_entity_dto() const;
    ServerResponseDTO build_greeting_dto() const;
    virtual ServerResponseDTO handle_command(Player& player, const std::string& command);
};

#endif
