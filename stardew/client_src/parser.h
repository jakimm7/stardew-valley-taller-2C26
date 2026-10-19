#ifndef PARSER_H
#define PARSER_H

#include <string>

#include "../common_src/dtos.h"

class Parser {
public:
    Parser() = default;

    CommandDTO parse_command(const std::string& line) const;

    ~Parser() = default;
};

#endif
