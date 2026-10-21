#ifndef DTOS_H
#define DTOS_H

#include <cstdint>
#include <string>

struct JoinLoadGame {};
struct TerrainMove {};
struct MapMove {};
struct PlayerInteract {};
struct ChestInteract{};
struct EntityInteract {};
struct ParcelInteract {};
struct InvetoryInteract {};

// DTO provisorio
struct OperationDTO {
    uint8_t operation_domain;
    uint8_t operation;
    std::string game_name;
    uint16_t game_id;
    std::string player_name;
    uint8_t movement_id;
    uint8_t location_id;
    uint16_t player_id;
    uint8_t entity_id;
    uint8_t npc_id;

    // iniciar partida
    OperationDTO(uint8_t operation_domain, uint8_t operation, std::string game_name, std::string player_name):
        operation_domain(operation_domain), operation(operation), game_name(game_name), game_id(0), player_name(player_name), movement_id(0), location_id(0),
        player_id(0), entity_id(0), npc_id(0)  {}
    // podriamos modificar lo de game id y que se genera random, desp veo

    // unirse o cargar partida
    OperationDTO(JoinLoadGame, uint8_t operation_domain, uint8_t operation, uint16_t game_id):
        operation_domain(operation_domain), operation(operation), game_name(""), game_id(game_id), player_name(""), movement_id(0), location_id(0),
        player_id(0), entity_id(0), npc_id(0)  {}

    // moverse en el terreno
    OperationDTO(TerrainMove, uint8_t operation_domain, uint8_t movement_id):
        operation_domain(operation_domain), operation(operation), game_name(""), game_id(0), player_name(""), movement_id(movement_id), location_id(0) ,
        player_id(0), entity_id(0), npc_id(0)  {}

    // moverse en el mapa
    OperationDTO(MapMove, uint8_t operation_domain, uint8_t location_id):
        operation_domain(operation_domain), operation(0), game_name(""), game_id(0), player_name(""), movement_id(0), location_id(location_id),
        player_id(0), entity_id(0), npc_id(0)  {}

    // interactuar con jugador
    OperationDTO(PlayerInteract, uint8_t operation_domain, uint8_t entity_id, uint8_t operation, uint16_t player_id):
        operation_domain(operation_domain), operation(operation), game_name(""), game_id(0), player_name(""), movement_id(0), location_id(0),
        player_id(player_id), entity_id(entity_id), npc_id(0)  {}

    // interactuar con cofre
    OperationDTO(ChestInteract, uint8_t operation_domain, uint8_t entity_id, uint8_t operation, uint16_t chest_id):
        operation_domain(operation_domain), operation(operation), game_name(""), game_id(0), player_name(""), movement_id(0), location_id(0),
        player_id(player_id), entity_id(entity_id), npc_id(chest_id)  {}

    // interactuar con comerciante, monstruo, cultivo o vaca
    OperationDTO(EntityInteract, uint8_t operation_domain, uint8_t entity_id, uint16_t npc_id):
        operation_domain(operation_domain), operation(0), game_name(""), game_id(0), player_name(""), movement_id(0), location_id(0),
        player_id(0), entity_id(entity_id), npc_id(npc_id) {}

    // interactuar con parcela de tierra
    OperationDTO(ParcelInteract, uint8_t operation_domain, uint8_t entity_id, uint8_t action_id, uint16_t parcel_id):
        operation_domain(operation_domain), operation(action_id), game_name(""), game_id(0), player_name(""), movement_id(0), location_id(0),
        player_id(0), entity_id(entity_id), npc_id(parcel_id) {}

    // interactuar con inventario
    OperationDTO(InvetoryInteract, uint8_t operation_domain, uint8_t entity_id, uint8_t item_id, uint16_t object_id):
        operation_domain(operation_domain), operation(item_id), game_name(""), game_id(0), player_name(""), movement_id(0), location_id(0),
        player_id(0), entity_id(entity_id), npc_id(object_id) {}
};

#endif
