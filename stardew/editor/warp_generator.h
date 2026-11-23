//
// Created by lorenzopuchetta on 18/11/26.
//

#ifndef STARDEW_VALLEY_WARP_GENERATOR_H
#define STARDEW_VALLEY_WARP_GENERATOR_H

#include <string>
#include <utility>

#include "../common_src/tile_catalog.h"
#include "../common_src/world_map.h"

class WarpGenerator {
public:
    explicit WarpGenerator(WorldMap& world, const TileCatalog& catalog);
    void generate();

private:
    WorldMap& world;
    const TileCatalog& catalog;

    Zone& zone(const std::string& id);
    Zone& mine(int level);
    static const EntityPlacement& entity(const Zone& zone, const std::string& type);

    int door_x(const EntityPlacement& e) const;
    int door_w(const EntityPlacement& e) const;
    static int door_y(const EntityPlacement& e) { return e.y + e.h - 1; }

    std::pair<int, int> arrival(const Zone& zone, const EntityPlacement& e) const;


    void link_one_way(Zone& from, const std::string& type_from, Zone& to, const std::string& type_to);
    void link_portals(Zone& a, const std::string& type_a, Zone& b, const std::string& type_b);
    void link_building(Zone& outside, const std::string& building_type, Zone& interior);
};

#endif  // STARDEW_VALLEY_WARP_GENERATOR_H
