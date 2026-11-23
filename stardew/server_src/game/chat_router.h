#ifndef STARDEW_VALLEY_CHAT_ROUTER_H
#define STARDEW_VALLEY_CHAT_ROUTER_H
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"

// Una respuesta que hay que mandarle a un jugador en particular.
struct ChatDelivery {
    uint16_t receive_id;
    ServerResponseDTO response;
};

// Decide a quien le llega cada mensaje de chat y que respuesta recibe cada uno:
//  - el remitente recibe CHAT/PLAYER_CHAT: la confirmacion (o el error) de su propio mensaje;
//  - cada receptor recibe SERVER_IMPULSE/CHAT_UPDATE: el mensaje que le escribieron.
class ChatRouter {
public:
    static constexpr size_t MAX_CHAT_LEN = 200;

    std::vector<ChatDelivery> route_message(uint16_t sender_id, const std::string& sender_name,
                                            const OperationDTO& op,
                                            const std::unordered_map<std::string, uint16_t>& connected_players) const;

private:
    ChatDelivery make_error_delivery(uint16_t receive_id, uint8_t sub_action,
                                     const std::string& error_msg) const;
    ChatDelivery make_confirmation(uint16_t sender_id, uint8_t sub_action, const std::string& receiver_name,
                                   const std::string& message) const;
    ChatDelivery make_chat_update(uint16_t receive_id, uint8_t sub_action, const std::string& sender_name,
                                  const std::string& message) const;
};

#endif //STARDEW_VALLEY_CHAT_ROUTER_H
