#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>
#include <vector>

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

struct MapInfoDTO {
    uint8_t map_id = 0;
    std::string name;
};

struct GameInfoDTO { // Queda para despúes muchachos, es para la petición de load_game
    uint16_t game_id = 0;
    std::string game_name;
    uint8_t players_count = 0;
};

struct EntityDTO {
    uint16_t entity_id = 0;
    uint8_t type = 0;
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;
    uint8_t direction = 0;
    uint8_t state = 0;
};

struct InventorySlotDTO {
    uint16_t item_id = 0;
    uint8_t quantity = 0;
};

struct ServerResponseDTO {
    uint8_t domain = 0;
    uint8_t action = 0;
    uint8_t status = 0;
    uint8_t sub_action = 0;
    uint16_t actor_id = 0;
    uint16_t target_id = 0;
    uint8_t map_id = 0;
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;
    uint16_t hp = 0;
    uint16_t energy = 0;
    uint16_t gold = 0;
    std::string join_code; // Este solo se usa en SETTINGS -> MULTUPLAYER
    std::string sender_name;
    std::string message;
    std::vector<EntityDTO> entities = {};
    std::vector<MapInfoDTO> maps = {};
    std::vector<GameInfoDTO> games = {};
    std::vector<InventorySlotDTO> items = {};
};

// Partida a la que entro el jugador y el id que le asigno.
struct JoinedGame {
    GameSession* session;
    uint16_t player_id;
};

#endif
