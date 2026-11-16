//
// Created by lorenzopuchetta on 9/11/26.
//

#include "world_template.h"

WorldMap make_default_world(const TileCatalog& catalog) {
    WorldMap world;
    world.set_name("New World");
    world.set_start_zone("farm");

    Zone farm("farm", ZoneKind::Farm, 40, 30, catalog.default_ground_for(ZoneKind::Farm));
    world.add_zone(std::move(farm));

    Zone town("town", ZoneKind::Town, 40, 30, catalog.default_ground_for(ZoneKind::Town));
    world.add_zone(std::move(town));

    Zone market("market", ZoneKind::Town, 40, 30, catalog.default_ground_for(ZoneKind::Town));
    world.add_zone(std::move(market));

    const uint16_t interior_fill = catalog.default_ground_for(ZoneKind::Interior);
    Zone home("home", ZoneKind::Interior, 40, 30, interior_fill);
    world.add_zone(std::move(home));

    Zone community_center("community_center", ZoneKind::Interior, 40, 30, interior_fill);
    world.add_zone(std::move(community_center));

    const uint16_t mine_fill = catalog.default_ground_for(ZoneKind::Mine);
    for (int i = 1; i <= MINE_LEVELS; i++) {
        Zone mine("mine_" + std::to_string(i), ZoneKind::Mine, 25, 20, mine_fill);
        mine.set_level(i);
        mine.set_darkness(i * 8);
        world.add_zone(std::move(mine));
    }

    return world;
}
