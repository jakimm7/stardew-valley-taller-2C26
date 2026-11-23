#ifndef FARM_H
#define FARM_H

#include <cstdint>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../common_src/zone.h"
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
    const Zone& land;
    bool can_till(int tile_x, int tile_y) const;
    std::optional<std::pair<uint16_t, uint16_t>> tile_in_front(const Player& player,
                                                               ServerResponseDTO& response) const;
    StorageChest* chest_at_tile(uint16_t tile_x, uint16_t tile_y);

public:
    Farm(const GameConfig& config, uint8_t zone, const Zone& land);

    void till_soil(Player& player, ServerResponseDTO& response);
    void water_crop(Player& player, uint16_t minute, ServerResponseDTO& response);
    bool water_all();
    void plant_seed(Player& player, uint16_t slot, uint16_t seed_type, ServerResponseDTO& response);
    bool try_harvest(Player& player, uint16_t minute, std::mt19937& rng,
                     ServerResponseDTO& response);
    void place_chest(Player& player, uint16_t slot, ServerResponseDTO& response);
    bool is_area_free(int tile_x, int tile_y, int width, int height) const;
    ServerResponseDTO chest_action(Player& player, const OperationDTO& dto);
    bool has_chest_near(const Player& player) const;

    uint16_t advance_day();
    bool update_time(uint16_t minute);
    uint16_t thirsty_crops() const;
    std::vector<EntityDTO> to_entity_dtos() const;
    void save_to(WorldSave& save) const;
    void load(const WorldSave& save);

    bool has_changed() const;
    void reset_changed();
};

#endif
