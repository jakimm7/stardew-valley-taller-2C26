//
// Created by lorenzopuchetta on 1/11/26.
//

#include "ChatRouter.h"

#include "protocol_constants.h"
#include "../server.h"

using namespace Protocol_constants;

ChatDelivery ChatRouter::make_error_delivery(uint16_t receive_id, uint8_t sub_action, const std::string& error_msg) const {
    uint8_t safe_mode = (sub_action == PRIVATE_CHAT) ? PRIVATE_CHAT : PUBLIC_CHAT;
    return ChatDelivery{
        .receive_id = receive_id,
        .response = ServerResponseDTO{
            .domain = CHAT,
            .action = PLAYER_CHAT,
            .status = STATUS_ERROR,
            .sub_action = safe_mode,
            .target_id = receive_id,
            .sender_name = "System",
            .message = error_msg
        }
    };
}

std::vector<ChatDelivery> ChatRouter::route_message(uint16_t sender_id, const std::string& sender_name,
    const OperationDTO& op, const std::unordered_map<std::string, uint16_t>& connected_players) const {

    if (op.message.empty()) {
        return {make_error_delivery(sender_id, op.sub_action, "The message cannot be empty.")};
    }
    if (op.message.size() > MAX_CHAT_LEN) {
        return {make_error_delivery(sender_id, op.sub_action, "The message exceeds the 200-character limit")}
    }
    if (op.sub_action == PUBLIC_CHAT) {
        ServerResponseDTO resp{
            .domain = CHAT,
            .action = PLAYER_CHAT,
            .status = STATUS_OK,
            .sub_action = PUBLIC_CHAT,
            .target_id = NONE_ID,
            .sender_name = sender_name,
            .message = op.message
        };
        std::vector<ChatDelivery> deliveries;
        deliveries.reserve(connected_players.size());
        for (const auto& [name, id] : connected_players) {
            deliveries.push_back(ChatDelivery{.receive_id = id, .response = resp});
        }
        return deliveries;
    }

    if (op.sub_action == PRIVATE_CHAT) {
        const std::string& target_name = op.player_name;

        if (target_name.empty()) {
            return {make_error_delivery(sender_id, PRIVATE_CHAT, "You must specify a recipient")};
        }
        if (target_name == sender_name) {
            return {make_error_delivery(sender_id, PRIVATE_CHAT, "You can't send a private message to yourself.")};
        }

        auto it = connected_players.find(target_name);
        if (it == connected_players.end()) {
            return {make_error_delivery(sender_id, PRIVATE_CHAT, "The player @" + target_name + " is not online")};
        }

        uint16_t target_id = it->second;
        ServerResponseDTO resp{
            .domain = CHAT,
            .action = PLAYER_CHAT,
            .status = STATUS_OK,
            .sub_action = PRIVATE_CHAT,
            .target_id = target_id,
            .sender_name = sender_name,
            .message = op.message
        };
        return {
            ChatDelivery{.receive_id = sender_id, .response = resp},
            ChatDelivery{.receive_id = target_id, .response = resp}
        };
    }
    return {};
}
