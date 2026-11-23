

#ifndef STARDEW_VALLEY_COLLISION_CALCULATOR_H
#define STARDEW_VALLEY_COLLISION_CALCULATOR_H


#include "tile_catalog.h"
#include "zone.h"

class CollisionCalculator {
public:
    explicit CollisionCalculator(const TileCatalog& catalog);

    std::vector<uint8_t> compute(const Zone& zone) const;

private:
    const TileCatalog& catalog;

    SolidArea blocked_area(const EntityPlacement& e) const;
    static void fill(std::vector<uint8_t>& grid, int cols, const SolidArea& area, uint8_t value);
};

#endif
