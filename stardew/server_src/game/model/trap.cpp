#include "trap.h"

#include "../../../common_src/map_constants.h"
#include "../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

Trap::Trap(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const TrapStats& stats, int phase):
        id(id),
        zone(zone),
        damage(stats.damage),
        period_ticks(stats.period_ticks),
        active_ticks(stats.active_ticks),
        elapsed(phase % stats.period_ticks),
        x(x),
        y(y) {}

int Trap::tile_x() const { return x / TILE_SIZE; }

int Trap::tile_y() const { return y / TILE_SIZE; }

bool Trap::advance(int ticks) {
    const bool was_active = is_active();
    elapsed = (elapsed + ticks) % period_ticks;
    if (!was_active && is_active())
        hit_this_cycle.clear();
    return was_active != is_active();
}

bool Trap::is_active() const { return elapsed < active_ticks; }

bool Trap::try_hit(uint16_t player_id, uint16_t px, uint16_t py) {
    if (!is_active() || !covers(px, py))
        return false;
    return hit_this_cycle.insert(player_id).second;
}

EntityDTO Trap::to_entity_dto() const {
    EntityDTO ent{};
    ent.entity_id = id;
    ent.type = ENTITY_TYPE_TRAP;
    ent.kind = kind();
    ent.pos_x = x;
    ent.pos_y = y;
    ent.state = is_active() ? TRAP_ACTIVE : TRAP_IDLE;
    return ent;
}
