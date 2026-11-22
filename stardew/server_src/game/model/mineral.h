#ifndef __MINERAL_H__
#define __MINERAL_H__

#include <cstdint>
#include <memory>
#include <optional>
#include <random>

#include "../../../common_src/dtos.h"
#include "../../config/minerals_config.h"

#include "item.h"

class Mineral {
private:
    uint16_t id;
    uint8_t zone;
    uint16_t x, y;
    uint16_t hits_left;
    uint16_t max_hits;

public:
    Mineral(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, uint16_t hits);
    virtual ~Mineral() = default;

    uint16_t get_id() const { return id; }
    uint8_t get_zone() const { return zone; }
    uint16_t get_x() const { return x; }
    uint16_t get_y() const { return y; }
    uint16_t get_hits_left() const { return hits_left; }
    bool is_broken() const { return hits_left == 0; }

    // Devuelve true si con este golpe se rompio la piedra.
    bool hit();

    virtual uint16_t item_type() const = 0;
    virtual uint8_t kind() const = 0;
    EntityDTO to_entity_dto() const;
    virtual std::optional<Item> roll_drop(std::mt19937& rng) const;
    virtual bool summons_orc_pack(std::mt19937& rng) const;
};

// `level` empieza en 1. Elige el mineral al azar segun su peso; el oro solo desde gold_min_level.
std::unique_ptr<Mineral> make_random_mineral(uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                                             int level, const MineralsConfig& cfg,
                                             std::mt19937& rng);

#endif
