#ifndef SERVER_SERIALIZER_H
#define SERVER_SERIALIZER_H

#include <vector>

#include "../../common_src/protocol.h"
#include "../../common_src/dtos.h"

class ServerSerializer {
private:
    Protocol& protocol;

    void send_entities(const std::vector<EntityDTO>& entities);
    void send_items(const std::vector<InventorySlotDTO>& items);

    void serialize_session(const ServerResponseDTO& dto);
    void serialize_movement(const ServerResponseDTO& dto);
    void serialize_map(const ServerResponseDTO& dto);
    void serialize_interact(const ServerResponseDTO& dto);
    void serialize_chat(const ServerResponseDTO& dto);
    void serialize_settings(const ServerResponseDTO& dto);

public:
    explicit ServerSerializer(Protocol& protocol);
    void serialize(const ServerResponseDTO& dto);
};

#endif
