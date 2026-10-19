#include "printer.h"

Printer::Printer(std::ostream& output_stream): out(output_stream) {}

void Printer::print_successful_join() const { out << "Union exitosa\n"; }

void Printer::print_unsuccessful_join() const { out << "Union fallida\n"; }

void Printer::print_successful_create() const { out << "Creacion exitosa\n"; }
void Printer::print_unsuccessful_create() const { out << "Creacion fallida\n"; }
