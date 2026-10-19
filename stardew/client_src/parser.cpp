#include "parser.h"

#include <sstream>
#include <stdexcept>

#include "constants.h"

CommandDTO Parser::parse_command(const std::string& line) const {
    std::istringstream string_stream(line);

    std::string operation;
    string_stream >> operation;

    int gameID = 0;

    if (operation == JOIN_STRING) {
        string_stream >> gameID;
        return CommandDTO(static_cast<uint8_t>(gameID));
    }

    if (operation == CREATE_STRING) {
        int required_players = 0;
        string_stream >> gameID >> required_players;

        return CommandDTO(static_cast<uint8_t>(required_players), static_cast<uint8_t>(gameID));
    }

    throw std::invalid_argument("Unknown command: " + operation);
}
