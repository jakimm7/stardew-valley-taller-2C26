//
// Created by lorenzopuchetta on 18/11/26.
//

#include "warp_generator.h"

#include <stdexcept>

WarpGenerator::WarpGenerator(WorldMap& world) : world(world) {}

Zone& WarpGenerator::zone(const std::string& id) {
    Zone* z = world.find_zone(id);
    if (!z) throw std::logic_error("WarpGenerator: falta la zona '" + id + "'");
    return *z;
}

Zone& WarpGenerator::mine(int level) {
    for (size_t i = 0; i < world.zone_count(); ++i) {
        Zone& z = world.get_zone(i);
        if (z.get_kind() == ZoneKind::Mine && z.get_level() == level) return z;
    }
    throw std::logic_error("WarpGenerator: falta la mina " + std::to_string(level));
}

const EntityPlacement& WarpGenerator::entity(const Zone& zone, const std::string& type) {
    for (const EntityPlacement& e : zone.get_entities()) {
        if (e.type == type) return e;
    }
    throw std::logic_error("WarpGenerator: falta '" + type + "' en '" + zone.get_id() + "'");
}

void WarpGenerator::link_portals(Zone& a, const std::string& type_a,
                                 Zone& b, const std::string& type_b) {
    const EntityPlacement& pa = entity(a, type_a);
    const EntityPlacement& pb = entity(b, type_b);
    a.add_warp(Warp{door_x(pa), door_y(pa), b.get_id(), door_x(pb), door_y(pb) + 1});
    b.add_warp(Warp{door_x(pb), door_y(pb), a.get_id(), door_x(pa), door_y(pa) + 1});
}

void WarpGenerator::link_building(Zone& outside, const std::string& building_type, Zone& interior) {
    const EntityPlacement& b = entity(outside, building_type);
    const int in_x = interior.get_cols() / 2;
    const int in_y = interior.get_rows() - 1;
    outside.add_warp(Warp{door_x(b), door_y(b), interior.get_id(), in_x, in_y - 1});
    interior.add_warp(Warp{in_x, in_y, outside.get_id(), door_x(b), door_y(b) + 1});
}

void WarpGenerator::generate() {
    for (size_t i = 0; i < world.zone_count(); ++i) {
        world.get_zone(i).clear_warps();
    }

    Zone& farm = zone(world.get_start_zone());
    Zone& town = zone(TOWN_ZONE_ID);

    link_building(farm, CABIN, zone(HOME_ZONE_ID));
    link_building(town, MARKET_BUILDING, zone(MARKET_ZONE_ID));
    link_building(town, COMMUNITY_CENTER_BUILDING, zone(COMMUNITY_CENTER_ZONE_ID));

    link_portals(farm, TO_TOWN, town, TO_FARM);
    link_portals(town, MINE_ENTRANCE, mine(1), LADDER_UP);
    for (int level = 1; level < MINE_LEVELS; ++level) {
        link_portals(mine(level), LADDER_DOWN, mine(level + 1), LADDER_UP);
    }
}
