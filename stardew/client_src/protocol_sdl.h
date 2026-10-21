//
// Created by lorenzopuchetta on 21/10/26.
//

#ifndef STARDEW_PROTOCOL_SDL_H
#define STARDEW_PROTOCOL_SDL_H

#include <vector>
#include <optional>

#include <../common_src/dtos.h>
#include <../common_src/protocol_constants.h>
#include <../common_src/socket.h>
#include <../common_src/protocol.h>

class ProtocolSdl {
private:
    Socket& skt;
    Protocol protocol;
public:
    explicit ProtocoloSdl(Socket& socket);

    void send_movement(uint8_t direction);
    std::optional<std::vector<EntityDTO>> recive_world_state();
};


#endif //STARDEW_PROTOCOL_SDL_H
