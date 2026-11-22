#ifndef TRAP_H
#define TRAP_H

#include <cstdint>
#include <unordered_set>

#include "../../../common_src/dtos.h"
#include "../../config/traps_config.h"

class Trap {
private:
    uint16_t id;
    uint8_t zone;
    uint16_t damage;
    int period_ticks;
    int active_ticks;
    int elapsed;
    std::unordered_set<uint16_t> hit_this_cycle;

protected:
    uint16_t x, y;

    int tile_x() const;
    int tile_y() const;

public:
    Trap(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const TrapStats& stats, int phase);
    virtual ~Trap() = default;

    bool advance(int ticks);
    bool is_active() const;
    bool try_hit(uint16_t player_id, uint16_t px, uint16_t py);

    uint16_t get_id() const { return id; }
    uint8_t get_zone() const { return zone; }
    uint16_t get_x() const { return x; }
    uint16_t get_y() const { return y; }
    uint16_t get_damage() const { return damage; }

    virtual bool covers(uint16_t px, uint16_t py) const = 0;
    virtual uint8_t kind() const = 0;
    virtual EntityDTO to_entity_dto() const;
};

#endif
