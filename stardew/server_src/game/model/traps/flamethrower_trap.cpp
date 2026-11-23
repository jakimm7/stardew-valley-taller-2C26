#include "flamethrower_trap.h"

#include "../../../../common_src/map_constants.h"
#include "../../../../common_src/protocol_constants.h"

using namespace MapConstants;
using namespace Protocol_constants;

FlamethrowerTrap::FlamethrowerTrap(uint16_t id, uint8_t zone, uint16_t x, uint16_t y,
                                   const TrapStats& stats, uint8_t direction, uint16_t range_tiles):
        Trap(id, zone, x, y, stats), direction(direction), range_tiles(range_tiles) {}

bool FlamethrowerTrap::covers(uint16_t px, uint16_t py) const {
    const int dx = px / TILE_SIZE - tile_x();
    const int dy = py / TILE_SIZE - tile_y();
    const bool horizontal = direction == LEFT || direction == RIGHT;
    if ((horizontal ? dy : dx) != 0)
        return false;
    const int sign = (direction == RIGHT || direction == DOWN) ? 1 : -1;
    const int distance = (horizontal ? dx : dy) * sign;
    return distance >= 1 && distance <= range_tiles;
}

uint8_t FlamethrowerTrap::kind() const { return TRAP_FLAMETHROWER; }

EntityDTO FlamethrowerTrap::to_entity_dto() const {
    EntityDTO ent = Trap::to_entity_dto();
    ent.direction = direction;
    ent.width = static_cast<uint16_t>(range_tiles * TILE_SIZE);
    return ent;
}
