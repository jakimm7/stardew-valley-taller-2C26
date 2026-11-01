//
// Created by lorenzopuchetta on 1/11/26.
//

#ifndef STARDEW_VALLEY_CHATROUTER_H
#define STARDEW_VALLEY_CHATROUTER_H
#include <cstdint>
#include <unordered_map>

#include "../common_src/dtos.h"

struct ChatDelivery {
    uint16_t receive_id;
    ServerResponseDTO response;
};

class ChatRouter {
public:
    static constexpr size_t MAX_CHAT_LEN = 200;

    std::vector<ChatDelivery> route_message(uint16_t sender_id
        , const std::string& sender_name, const OperationDTO& op,
        const std::unordered_map<std::string, uint16_t>& connected_players) const;

private:
    ChatDelivery make_system_notice(uint16_t receive_id, uint8_t subaction, const std::string& error_msg) const;
};  

#endif //STARDEW_VALLEY_CHATROUTER_H
