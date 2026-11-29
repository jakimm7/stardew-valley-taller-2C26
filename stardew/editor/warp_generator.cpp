//
// Created by lorenzopuchetta on 18/11/26.
//

#include "warp_generator.h"

#include <stdexcept>

WarpGenerator::WarpGenerator(WorldMap& world, const TileCatalog& catalog):
        world(world), catalog(catalog) {}

Zone& WarpGenerator::zone(const std::string& id) {
    Zone* z = world.find_zone(id);
    if (!z)
        throw std::logic_error("WarpGenerator: falta la zona '" + id + "'");
    return *z;
}

Zone& WarpGenerator::mine(int level) {
    for (size_t i = 0; i < world.zone_count(); ++i) {
        Zone& z = world.get_zone(i);
        if (z.get_kind() == ZoneKind::Mine && z.get_level() == level)
            return z;
    }
    throw std::logic_error("WarpGenerator: falta la mina " + std::to_string(level));
}

const EntityPlacement& WarpGenerator::entity(const Zone& zone, const std::string& type) {
    for (const EntityPlacement& e: zone.get_entities()) {
        if (e.type == type)
            return e;
    }
    throw std::logic_error("WarpGenerator: falta '" + type + "' en '" + zone.get_id() + "'");
}

int WarpGenerator::door_x(const EntityPlacement& e) const {
    const EntityDef* def = catalog.find_entity(e.type);
    return e.x + (def ? def->door_column() : e.w / 2);
}

int WarpGenerator::door_w(const EntityPlacement& e) const {
    const EntityDef* def = catalog.find_entity(e.type);
    return def ? def->door_w : 1;
}

int WarpGenerator::door_y(const EntityPlacement& e) const {
    const EntityDef* def = catalog.find_entity(e.type);
    return e.y + e.h - 1 - (def ? def->door_up : 0);
}

std::pair<int, int> WarpGenerator::arrival(const Zone& zone, const EntityPlacement& e) const {
    const std::pair<int, int> below{door_x(e), e.y + e.h};
    const std::pair<int, int> candidates[] = {
            below, {door_x(e), e.y - 1}, {e.x - 1, door_y(e)}, {e.x + e.w, door_y(e)}};
    for (const auto& [x, y]: candidates) {
        if (zone.is_walkable(x, y))
            return {x, y};
    }
    return below;
}


void WarpGenerator::link_one_way(Zone &from, const std::string &type_from, Zone &to, const std::string &type_to) {
    const EntityPlacement& portal = entity(from, type_from);
    const auto [to_x, to_y] = arrival(to, entity(to, type_to));
    from.add_warp(Warp{door_x(portal), door_y(portal), to.get_id(), to_x, to_y});
}

void WarpGenerator::link_portals(Zone& a, const std::string& type_a, Zone& b,
                                 const std::string& type_b) {
    link_one_way(a, type_a, b, type_b);
    link_one_way(b, type_b, a, type_a);
}

void WarpGenerator::link_building(Zone& outside, const std::string& building_type, Zone& interior) {
    const EntityPlacement& b = entity(outside, building_type);
    const bool custom_door =
            interior.has_door() && interior.in_bounds(interior.get_door_x(), interior.get_door_y());
    const int in_x = custom_door ? interior.get_door_x() : interior.get_cols() / 2;
    const int in_y = custom_door ? interior.get_door_y() : interior.get_rows() - 1;
    const auto [out_x, out_y] = arrival(outside, b);
    for (int i = 0; i < door_w(b); ++i) {
        outside.add_warp(Warp{door_x(b) + i, door_y(b), interior.get_id(), in_x, in_y - 1});
    }
    interior.add_warp(Warp{in_x, in_y, outside.get_id(), out_x, out_y});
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
        link_one_way(mine(level), LADDER_DOWN, mine(level + 1), LADDER_UP);
        link_one_way(mine(level + 1), LADDER_UP, town, MINE_ENTRANCE);
    }
}
