#ifndef FARM_H
#define FARM_H

#include <cstdint>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "../../common_src/dtos.h"
#include "../config/game_config.h"
#include "model/farm_land.h"
#include "model/storage_chest.h"

#include "game_saver.h"
#include "player.h"

class Farm {
private:
    const GameConfig& config;
    uint8_t zone;
    FarmLand farm_land;
    std::vector<StorageChest> chests;  // cofres para guardar items, colocados en la granja
    uint16_t next_chest_id = 0;
    bool changed = false;
    uint16_t minute = 0;  // minutos de hoy: define en que ventana de riego esta cada cultivo

    std::optional<std::pair<uint16_t, uint16_t>> tile_in_front(const Player& player,
                                                               ServerResponseDTO& response) const;
    StorageChest* chest_at_tile(uint16_t tile_x, uint16_t tile_y);

public:
    Farm(const GameConfig& config, uint8_t zone);

    void till_soil(Player& player, ServerResponseDTO& response);
    void water_crop(Player& player, uint16_t minute, ServerResponseDTO& response);
    void plant_seed(Player& player, uint16_t slot, uint16_t seed_type, ServerResponseDTO& response);
    // Si el jugador tiene un cultivo maduro adelante, lo cosecha y devuelve true.
    // Devuelve false si no hay nada para cosechar, para que el item haga su accion normal.
    bool try_harvest(Player& player, uint16_t minute, std::mt19937& rng,
                     ServerResponseDTO& response);
    // Coloca el cofre del slot en la baldosa de adelante (solo en la granja).
    void place_chest(Player& player, uint16_t slot, ServerResponseDTO& response);
    // No hay tierra arada ni cofres en ese rectangulo de baldosas (para colocar un mueble).
    bool is_area_free(int tile_x, int tile_y, int width, int height) const;
    // INTERACT/CHEST: ver, guardar o sacar items de un cofre que el jugador tiene cerca.
    ServerResponseDTO chest_action(Player& player, const OperationDTO& dto);

    uint16_t advance_day();
    // Avanza el reloj de la granja a `minute` (minutos de hoy). Devuelve true si empezo una
    // ventana de riego de algun cultivo, o sea que hay cultivos que vuelven a pedir agua.
    bool update_time(uint16_t minute);
    // Cultivos que piden agua ahora.
    uint16_t thirsty_crops() const;
    std::vector<EntityDTO> to_entity_dtos() const;
    void save_to(WorldSave& save) const;
    void load(const WorldSave& save);

    bool has_changed() const;
    void reset_changed();
};

#endif
