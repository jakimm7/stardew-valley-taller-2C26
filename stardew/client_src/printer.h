#ifndef PRINTER_H
#define PRINTER_H

#include <iostream>
#include <vector>

#include "../common_src/dtos.h"

class Printer {

    std::ostream& out;

public:
    explicit Printer(std::ostream& output_stream);

    void print_successful_join() const;

    void print_unsuccessful_join() const;

    void print_successful_create() const;
    void print_unsuccessful_create() const;

    void print_list_of_games(const std::vector<GameInfo>& games) const;
};

#endif
