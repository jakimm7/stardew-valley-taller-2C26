//
// Created by lorenzopuchetta on 9/11/26.
//

#ifndef STARDEW_VALLEY_WORLD_TEMPLATE_H
#define STARDEW_VALLEY_WORLD_TEMPLATE_H

#include <string>

#include "../common_src/tile_catalog.h"
#include "../common_src/world_map.h"

// Arma el mundo con el que arranca "New World": granja, pueblo, interiores y las 10 minas.
class WorldTemplate {
public:
    explicit WorldTemplate(const TileCatalog& catalog);

    WorldMap build() const;

    Zone make_interior(const std::string& id) const;

private:
    const TileCatalog& catalog;

    Zone make_mine(int level) const;
};

#endif  // STARDEW_VALLEY_WORLD_TEMPLATE_H
