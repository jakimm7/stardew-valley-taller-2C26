#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>
#include <utility>

struct OperationDTO {
    uint8_t domain = 0;
    uint8_t action = 0;
    uint8_t sub_action = 0;
    uint16_t target_id = 0;
    uint16_t sub_target_id = 0;
    uint8_t moved_quantity = 0;
    uint8_t map_id = 0;
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;
    std::string game_name;
    std::string player_name;
    std::string join_code;
    std::string message;

    // Constructor 1: Crear partida
    OperationDTO(uint8_t domain, uint8_t action, std::string game_name, std::string player_name, uint8_t map_id)
        : domain(domain), action(action), map_id(map_id), game_name(std::move(game_name)), player_name(std::move(player_name)) {}

    // Constructor 2: Solo 2 uint8_t (Movement, Map, ListMaps, ListGames, Multiplayer y Exit Game)
    OperationDTO(uint8_t domain, uint8_t action)
        : domain(domain), action(action) {}

    // Constructor 3: 2 uint8_t + 2 strings (Join Game)
    OperationDTO(uint8_t domain, uint8_t action, std::string join_code, std::string player_name)
        : domain(domain), action(action), player_name(std::move(player_name)), join_code(std::move(join_code)) {}

    // Constructor 4: 2 uint8_t + 1 uint16_t (Load Game, Multiplayer/Exit y Entidades de 2 bytes)
    OperationDTO(uint8_t domain, uint8_t action, uint16_t id)
        : domain(domain), action(action), target_id(id) {}

    // Constructor 5: 3 uint8_t + 1 uint16_t (Interact de 3 bytes, excepto con el cofre, los muebles en el inventario
    // y al cultivar una parcela)
    OperationDTO(uint8_t domain, uint8_t action, uint8_t sub_action, uint16_t id)
        : domain(domain), action(action), sub_action(sub_action), target_id(id) {}

    // Constructor 6: 3 uint8_t + 1 uint16_t + string (Player Chat)
    OperationDTO(uint8_t domain, uint8_t action, uint8_t sub_action, uint16_t id, std::string msg)
        : domain(domain), action(action), sub_action(sub_action), target_id(id), message(std::move(msg)) {}

    // Constructor 7: 2 uint8_t + 1 uint16_t + string (Merchant Chat - delega al 6)
    OperationDTO(uint8_t domain, uint8_t action, uint16_t id, std::string msg)
        : OperationDTO(domain, action, 0, id, std::move(msg)) {}

    // Constructor 8: 3 uint8_t (Sound/Music Control)
    OperationDTO(uint8_t domain, uint8_t action, uint8_t sub_action)
        : domain(domain), action(action), sub_action(sub_action) {}

    // Constructor 9: 3 uint8_t + 2 uint16_t + 1 uint8_t (Interactuar con cofre)
    OperationDTO(uint8_t domain, uint8_t action, uint8_t sub_action, uint16_t object_id, uint16_t chest_id, uint8_t moved_quantity)
        : domain(domain), action(action), sub_action(sub_action), target_id(object_id), sub_target_id(chest_id), moved_quantity(moved_quantity) {}

    // Constructor 10: 3 uint8_t + 3 uint16_t (Interactuar con un mueble desde el inventario)
    OperationDTO(uint8_t domain, uint8_t action, uint8_t sub_action, uint16_t id, uint16_t pos_x, uint16_t pos_y)
        : domain(domain), action(action), sub_action(sub_action), target_id(id), pos_x(pos_x), pos_y(pos_y) {}

    // Constructor 11: 3 uint8_t + 1 uint16_t + 1 uint8_t (Para cultivar una parcela)
    OperationDTO(uint8_t domain, uint8_t action, uint8_t sub_action, uint16_t parcel_id, uint8_t seed_id)
        : domain(domain), action(action), sub_action(sub_action), target_id(parcel_id), sub_target_id(seed_id) {}
};
#endif