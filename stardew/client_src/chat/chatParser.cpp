//
// Created by lorenzopuchetta on 1/11/26.
//

#include "chatParser.h"

#include "protocol_constants.h"

using namespace Protocol_constants;

std::optional<OperationDTO> chatParser::parse(const std::string& raw_line, std::optional<uint16_t> active_merchant_id) {
    if (raw_line.empty()) {
        return std::nullopt;
    }
    if (raw_line[0] == '/') {
        std::string content = raw_line.substr(1);
        if (content.empty()) {
            return std::nullopt;
        }

        if (active_merchant_id.has_value()) {
            return OperationDTO{
                .domain = CHAT,
                .action = MERCHANT_CHAT,
                .target_id = active_merchant_id.value(),
                .message = std::move(content)
            };
        }

        return OperationDTO{
            .domain = CHAT,
            .action = PLAYER_CHAT,
            .sub_action = CHEAT,
            .target_id = NONE_ID,
            .message = std::move(content)
        };
    }
    if (raw_line[0] == '@') {
        size_t space_pos = raw_line.find(' ');
        if (space_pos == std::string::npos || space_pos <= 0) {
            return std::nullopt;
        }

        std::string target_name = raw_line.substr(1, space_pos - 1);

        size_t msg_start = raw_line.find_first_not_of(' ', space_pos);
        if (msg_start == std::string::npos) {
            return std::nullopt;
        }

        std::string msg = raw_line.substr(msg_start);
        return OperationDTO{
            .domain = CHAT,
            .action = PLAYER_CHAT,
            .sub_action = PRIVATE_CHAT,
            .player_name = std::move(target_name),
            .message = std::move(msg),
        };
    }
    return OperationDTO{
        .domain = CHAT,
        .action = PLAYER_CHAT,
        .sub_action = PUBLIC_CHAT,
        .target_id = NONE_ID,
        .message = raw_line
    };
}
