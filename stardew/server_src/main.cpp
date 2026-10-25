#include <exception>
#include <iostream>

#include "server.h"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " <puerto> <archivo_config.toml>\n";
        return 1;
    }
    try {
        Server server(argv[1], argv[2]);
        server.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
