//
// Created by lorenzopuchetta on 9/11/26.
//

#include "world_template.h"

WorldTemplate::WorldTemplate(const TileCatalog& catalog) : catalog(catalog) {}

WorldMap WorldTemplate::build() const {
    WorldMap world;
    world.set_name("New World");
    world.set_start_zone(FARM_ZONE_ID);

    Zone farm(FARM_ZONE_ID, ZoneKind::Farm, 40, 30, catalog.default_ground_for(ZoneKind::Farm));
    farm.set_spawn(farm.get_cols() / 2, farm.get_rows() / 2);
    world.add_zone(farm);

    Zone town(TOWN_ZONE_ID, ZoneKind::Town, 40, 30, catalog.default_ground_for(ZoneKind::Town));
    town.set_spawn(town.get_cols() / 2, town.get_rows() / 2);
    world.add_zone(town);

    world.add_zone(make_interior(MARKET_ZONE_ID));
    world.add_zone(make_interior(HOME_ZONE_ID));
    world.add_zone(make_interior(COMMUNITY_CENTER_ZONE_ID));

    for (int level = 1; level <= MINE_LEVELS; ++level) {
        world.add_zone(make_mine(level));
    }

    return world;
}

Zone WorldTemplate::make_interior(const std::string& id) const {
    Zone interior(id, ZoneKind::Interior, 16, 12, catalog.default_ground_for(ZoneKind::Interior));
    interior.set_spawn(interior.get_cols() / 2, interior.get_rows() / 2);
    return interior;
}

Zone WorldTemplate::make_mine(int level) const {
    Zone mine("mine_" + std::to_string(level), ZoneKind::Mine, 25, 20,
              catalog.default_ground_for(ZoneKind::Mine));
    mine.set_level(level);
    mine.set_darkness(level * 8);
    mine.set_spawn(mine.get_cols() / 2, mine.get_rows() / 2);
    return mine;
}
