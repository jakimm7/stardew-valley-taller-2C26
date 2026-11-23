#ifndef STARDEW_VALLEY_CHAT_PARSER_H
#define STARDEW_VALLEY_CHAT_PARSER_H
#include <cstdint>
#include <optional>
#include <string>

#include "../../common_src/dtos.h"


class ChatParser {
private:
    static std::optional<OperationDTO> parse_cheat(const std::string& command);

public:
    static std::optional<OperationDTO> parse(
            const std::string& raw_line, std::optional<uint16_t> active_merchant_id = std::nullopt);
};


#endif  // STARDEW_VALLEY_CHAT_PARSER_H
