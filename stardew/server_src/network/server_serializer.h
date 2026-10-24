//
// Created by lorenzopuchetta on 23/10/26.
//

#ifndef STARDEW_SERVER_SERIALIZER_H
#define STARDEW_SERVER_SERIALIZER_H

#include "../../common_src/protocol.h"
#include "../../common_src/dtos.h"

class ServerSerializer {
private:
    Protocol& protocol;

    void send_header(const ServerResponseDTO& dto);
    void send_entities(const std::vector<EntityDTO>& entities);
    void send_items(const std::vector<InventorySlotDTO>& items);

    void serializer_session(const ServerResponseDTO& dto);
    void serializer_movement(const ServerResponseDTO& dto);
    void serializer_map(const ServerResponseDTO& dto);
    void serializer_settings(const ServerResponseDTO& dto);

public:
    explicit ServerSerializer(Protocol& protocol);
    void serialize(const ServerResponseDTO& dto);
};

#endif //STARDEW_SERVER_SERIALIZER_H
