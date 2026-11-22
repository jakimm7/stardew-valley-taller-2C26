#include "spike_trap.h"

#include "../../../../common_src/map_constants.h"
#include "../../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

SpikeTrap::SpikeTrap(uint16_t id, uint8_t zone, uint16_t x, uint16_t y, const TrapStats& stats,
                     int phase):
        Trap(id, zone, x, y, stats, phase) {}

bool SpikeTrap::covers(uint16_t px, uint16_t py) const {
    return px / TILE_SIZE == tile_x() && py / TILE_SIZE == tile_y();
}

uint8_t SpikeTrap::kind() const { return TRAP_SPIKES; }
