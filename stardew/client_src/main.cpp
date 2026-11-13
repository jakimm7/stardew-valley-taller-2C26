#include <exception>
#include <iostream>

#include "client.h"

int main(int argc, char* argv[]) {
    try {
        Client client(argc, argv);
        return client.run();
    } catch (const std::exception& error) {
        std::cerr << "Error del cliente: " << error.what() << '\n';
        return 1;
    }
}
