#include "data_dir.h"

#include <filesystem>
#include <stdexcept>
#include <string>

void DataDir::enter() {
    std::error_code error;
    std::filesystem::current_path(TALLER_DATA_DIR, error);
    if (error)
        throw std::runtime_error(std::string("No se encontro la carpeta de datos ") +
                                 TALLER_DATA_DIR + ": " + error.message());
}
