//
// Created by lorenzopuchetta on 17/11/26.
//

#include "collision_calculator.h"

CollisionCalculator::CollisionCalculator(const TileCatalog& catalog) : catalog(catalog) {}

std::vector<uint8_t> CollisionCalculator::compute(const Zone& zone) const {
    const int cols = zone.get_cols();
    const int rows = zone.get_rows();
    std::vector<uint8_t> collision(static_cast<size_t>(cols) * rows, 0);
    auto at = [cols](int x, int y) { return static_cast<size_t>(y) * cols + x; };

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            if (!catalog.is_walkable(zone.ground_at(x, y)) || !catalog.is_walkable(zone.object_at(x, y))) {
                collision[at(x, y)] = 1;
            }
        }
    }

    for (const EntityPlacement& e : zone.get_entities()) {
        const EntityDef* def = catalog.find_entity(e.type);
        if (def && !def->solid) continue;
        for (int y = e.y; y < e.y + e.h; ++y) {
            for (int x = e.x; x < e.x + e.w; ++x) {
                collision[at(x, y)] = 1;
            }
        }
    }

    for (const Warp& w : zone.get_warps()) {
        collision[at(w.x, w.y)] = 0;
    }
    return collision;
}
