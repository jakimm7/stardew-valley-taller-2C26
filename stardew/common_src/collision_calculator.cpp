//
// Created by lorenzopuchetta on 17/11/26.
//

#include "collision_calculator.h"

CollisionCalculator::CollisionCalculator(const TileCatalog& catalog) : catalog(catalog) {}

std::vector<uint8_t> CollisionCalculator::compute(const Zone& zone) const {
    const int cols = zone.get_cols();
    const int rows = zone.get_rows();
    std::vector<uint8_t> collision(static_cast<size_t>(cols) * rows, 0);

    // 1. Suelo u objeto no caminable
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            if (!catalog.is_walkable(zone.ground_at(x, y)) || !catalog.is_walkable(zone.object_at(x, y))) {
                collision[static_cast<size_t>(y) * cols + x] = 1;
            }
        }
    }
    // 2. La parte solida de cada entidad
    for (const EntityPlacement& e : zone.get_entities()) {
        fill(collision, cols, blocked_area(e), 1);
    }
    // 3. Las celdas de warp siempre se pueden pisar (puertas, escaleras)
    for (const Warp& w : zone.get_warps()) {
        collision[static_cast<size_t>(w.y) * cols + w.x] = 0;
    }
    return collision;
}

SolidArea CollisionCalculator::blocked_area(const EntityPlacement& e) const {
    const EntityDef* def = catalog.find_entity(e.type);
    if (!def) return {e.x, e.y, e.w, e.h};
    if (!def->solid) return {};
    const SolidArea local = def->solid_area.value_or(SolidArea{0, 0, e.w, e.h});
    return {e.x + local.x, e.y + local.y, local.w, local.h};
}

void CollisionCalculator::fill(std::vector<uint8_t>& grid, int cols, const SolidArea& area, uint8_t value) {
    for (int y = area.y; y < area.y + area.h; ++y) {
        for (int x = area.x; x < area.x + area.w; ++x) {
            grid[static_cast<size_t>(y) * cols + x] = value;
        }
    }
}
