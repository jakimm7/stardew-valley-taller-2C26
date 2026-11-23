#include "chat_parser.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <sstream>

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

std::optional<OperationDTO> ChatParser::parse(const std::string& raw_line,
                                              std::optional<uint16_t> active_merchant_id) {
    if (raw_line.empty()) {
        return std::nullopt;
    }
    if (raw_line[0] == '/') {
        std::string content = raw_line.substr(1);
        if (content.empty()) {
            return std::nullopt;
        }

        if (active_merchant_id.has_value()) {
            return OperationDTO{.domain = CHAT,
                                .action = MERCHANT_CHAT,
                                .target_id = active_merchant_id.value(),
                                .message = std::move(content)};
        }

        return parse_cheat(content);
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
    return OperationDTO{.domain = CHAT,
                        .action = PLAYER_CHAT,
                        .sub_action = PUBLIC_CHAT,
                        .target_id = NONE_ID,
                        .message = raw_line};
}

// /vida N, /energia N, /oro N (negativo quita), /bundle N, /bundles, /nivel, /cultivos, /animales
std::optional<OperationDTO> ChatParser::parse_cheat(const std::string& command) {
    static const std::map<std::string, uint8_t> without_amount = {
            {"bundles", COMPLETE_ALL_BUNDLES},
            {"nivel", COMPLETE_DUNGEON_LVL},
            {"cultivos", CARE_ALL_CROPS},
            {"animales", CARE_ALL_ANIMALS},
    };
    static const std::map<std::string, uint8_t> with_amount = {
            {"vida", SET_HP},
            {"energia", SET_ENERGY},
            {"oro", ADD_GOLD},
            {"bundle", COMPLETE_BUNDLE},
    };

    std::istringstream words(command);
    std::string name;
    words >> name;

    auto simple = without_amount.find(name);
    if (simple != without_amount.end())
        return OperationDTO{.domain = CHEAT, .action = simple->second};

    auto with = with_amount.find(name);
    long amount = 0;
    if (with == with_amount.end() || !(words >> amount))
        return std::nullopt;

    OperationDTO operation{.domain = CHEAT, .action = with->second};
    if (with->second == ADD_GOLD && amount < 0) {
        operation.action = REMOVE_GOLD;
        amount = -amount;
    }
    if (amount < 0)
        return std::nullopt;
    if (with->second == COMPLETE_BUNDLE) {
        operation.sub_action = static_cast<uint8_t>(std::min<long>(amount, UINT8_MAX));
    } else {
        operation.cheat_amount = static_cast<uint16_t>(std::min<long>(amount, UINT16_MAX));
    }
    return operation;
}
