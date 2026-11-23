//
// Created by lorenzopuchetta on 22/11/26.
//

#ifndef STARDEW_VALLEY_FOOTPRINT_SYNC_H
#define STARDEW_VALLEY_FOOTPRINT_SYNC_H

#include <string>
#include <vector>

#include "../common_src/tile_catalog.h"
#include "../common_src/world_map.h"

class FootprintSync {
public:
    explicit FootprintSync(const TileCatalog& catalog);

    std::vector<std::string> apply(WorldMap& world) const;

private:
    const TileCatalog& catalog;

    void apply(Zone& zone, std::vector<std::string>& warnings) const;
};


#endif  // STARDEW_VALLEY_FOOTPRINT_SYNC_H
