//
// Created by lorenzopuchetta on 17/11/26.
//

#ifndef STARDEW_VALLEY_COLLISION_CALCULATOR_H
#define STARDEW_VALLEY_COLLISION_CALCULATOR_H

#include <cstdint>
#include <vector>

#include "tile_catalog.h"
#include "zone.h"

// Calcula que celdas de una zona no se pueden caminar (1 = bloqueada).
// La usa el editor al guardar y para el overlay, el servidor solo lee el resultado.
class CollisionCalculator {
public:
    explicit CollisionCalculator(const TileCatalog& catalog);

    std::vector<uint8_t> compute(const Zone& zone) const;

private:
    const TileCatalog& catalog;

    // Rectangulo (en celdas de la zona) que bloquea la entidad. Vacio (w = 0) si no bloquea.
    SolidArea blocked_area(const EntityPlacement& e) const;
    static void fill(std::vector<uint8_t>& grid, int cols, const SolidArea& area, uint8_t value);
};

#endif  // STARDEW_VALLEY_COLLISION_CALCULATOR_H
