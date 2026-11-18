#ifndef FARM_LAND_H
#define FARM_LAND_H

#include <cstdint>
#include <map>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "../../../common_src/dtos.h"
#include "../game_saver.h"

#include "crop.h"
#include "item.h"

class FarmLand {
private:
    std::map<std::pair<uint16_t, uint16_t>, std::optional<Crop>> tilled_tiles;

public:
    bool till(uint16_t tile_x, uint16_t tile_y);
    bool is_tilled(uint16_t tile_x, uint16_t tile_y) const;
    bool plant(uint16_t tile_x, uint16_t tile_y, const Crop& crop);

    // Riega el cultivo de esa baldosa a `minute` minutos del dia. False si no hay cultivo, ya
    // estaba regado, esta maduro o reseco.
    bool water(uint16_t tile_x, uint16_t tile_y, uint16_t minute);
    // Item (con su calidad) que da el cultivo de esa baldosa si se cosecha ahora, a `minute`
    // minutos del dia; nullopt si no hay nada maduro para cosechar.
    std::optional<Item> mature_harvest(uint16_t tile_x, uint16_t tile_y, uint16_t minute,
                                       const CropQualityConfig& cfg, std::mt19937& rng) const;
    // Saca el cultivo y deja la tierra arada, lista para volver a plantar.
    void clear_crop(uint16_t tile_x, uint16_t tile_y);
    // Si el cultivo de esa baldosa se reseco, lo saca y devuelve true.
    bool clear_withered(uint16_t tile_x, uint16_t tile_y);
    // Al empezar un dia: crecen los regados, los que no se regaron suman un dia seco y se
    // pierde el riego de todos. Devuelve cuantos cultivos se resecaron hoy.
    uint16_t advance_day();
    // Cultivos que siguen creciendo y todavia hay que regar hoy.
    uint16_t thirsty_crops() const;

    std::vector<EntityDTO> to_entity_dtos() const;
    std::vector<TileSave> to_save() const;
    void load(const std::vector<TileSave>& tiles, const CropsConfig& crops_config);
};

#endif
