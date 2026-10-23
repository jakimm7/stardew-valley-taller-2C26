#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>

struct OperationDTO {
    uint8_t domain = 0;
    uint8_t action = 0;
    uint8_t sub_action = 0;
    uint16_t target_id = 0;
    uint16_t sub_target_id = 0;   // CHEST: id del cofre. PARCEL/cultivar: id de la semilla
    uint8_t moved_quantity = 0;   // CHEST: unidades a mover
    uint8_t map_id = 0;
    uint16_t pos_x = 0;           // INVENTORY/mueble
    uint16_t pos_y = 0;           // INVENTORY/mueble
    std::string game_name = "";
    std::string player_name = "";
    std::string join_code = "";
    std::string message = "";
};

#endif