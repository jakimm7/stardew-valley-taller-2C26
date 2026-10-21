#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>
#include <utility>

struct OperationDTO {
    uint8_t domain = 0;       // SESION_ADMIN, MOVEMENT, MAP, INTERACT
    uint8_t action = 0;       // CREATE_GAME, UP/DOWN, FARM/MARKET, PLAYER/CHEST/COW...
    uint8_t sub_action = 0;   // Acción secundaria (OPEN, WATER, GIFT, item_id...)
    uint16_t target_id = 0;   // ID de 16 bits (game_id, player_id, chest_id, parcel_id, npc_id...)
    std::string game_name = "";
    std::string player_name = "";

    // Constructor 1: Dominio + Acción + 2 Strings (Crear partida)
    OperationDTO(uint8_t dom, uint8_t act, std::string game_name, std::string player_name)
        : domain(dom), action(act), game_name(std::move(game_name)), player_name(std::move(player_name)) {}

    // Constructor 2: Solo 2 uint8_t (Movement y Map)
    OperationDTO(uint8_t domain, uint8_t action)
        : domain(domain), action(action) {}

    // Constructor 3: 2 uint8_t + 1 uint16_t (Join/Load Game, y EntityInteract: Merchant, Monster, Crop, Cow)
    OperationDTO(uint8_t domain, uint8_t action, uint16_t id)
        : domain(domain), action(action), target_id(id) {}

    // Constructor 4: 3 uint8_t + 1 uint16_t (Player, Chest, Parcel, Inventory)
    OperationDTO(uint8_t domain, uint8_t action, uint8_t sub_action, uint16_t id)
        : domain(domain), action(action), sub_action(sub_action), target_id(id) {}
};

struct EntityDTO {
    uint32_t id;
    uint16_t x;
    uint16_t y;
    bool facing_left;
};

#endif
