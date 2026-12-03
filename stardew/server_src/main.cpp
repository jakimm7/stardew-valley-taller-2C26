#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include "../common_src/data_dir.h"

#include "server.h"

#define IDX_PORT 0

std::string config_path() {
    const char* home = std::getenv("HOME");
    if (home) {
        std::string installed = std::string(home) + "/.config/stardew_valley/server.toml";
        if (std::filesystem::exists(installed))
            return installed;
    }
    return "config/server.toml";
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: " << argv[IDX_PORT] << " <puerto>\n";
        return EXIT_FAILURE;
    }
    try {
        DataDir::enter();
        Server server(argv[1], config_path());
        server.run();
        return EXIT_SUCCESS;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return EXIT_FAILURE;
    }
}
