#include <exception>
#include <iostream>

#include "server.h"

#define ARGS 2
#define IDX_SERVICENAME 1
int main(int argc, const char* argv[]) {

    if (argc != ARGS) {
        std::cerr << "Correct use: ./server <servicename>\n";
        return 1;
    }

    try {
        std::string servicename = argv[IDX_SERVICENAME];
        Server server(servicename);
        server.run();
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
