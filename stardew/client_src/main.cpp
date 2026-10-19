#include <cstdlib>
#include <exception>
#include <iostream>

#include "client.h"

#define ARGS 3
#define IDX_HOSTNAME 1
#define IDX_SERVICENAME 2

int main(int argc, const char* argv[]) {
    if (argc != ARGS) {
        std::cerr << "Correct use: ./cliente <hostname> <servicename>\n";
        return 1;
    }

    try {
        std::string hostname = argv[IDX_HOSTNAME];
        std::string servicename = argv[IDX_SERVICENAME];
        Client client(hostname, servicename);
        client.run();
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
