//
// Created by lorenzopuchetta on 9/11/26.
//

#include "world_template.h"

#include <string>
#include <vector>

// Interior dibujado en una sola imagen, estirada sobre la zona. En `floor`, '.' es piso y '#'
// pared o mueble; cada string es una fila de baldosas.
struct BackdropInterior {
    const char* image;
    std::vector<const char*> floor;
    int door_x;
    int door_y;
};

namespace {
constexpr uint16_t DARKNESS_TILE = 12;

// Map_Pierre's_General_Store.png (1x): 23x19 baldosas. Solo bloquea el negro de afuera del local
const BackdropInterior PIERRE_STORE{
        "Market/World/StradewValley/Map_Pierre's_General_Store.png",
        {
                "#...............#######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".................######",
                ".......................",
                ".......................",
                ".......................",
                "######..#..............",
                "######..#..............",
                "#########..............",
                "#######################",
        },
        6, 16};

// house_map.png (4x, baldosas de 64 px): 11x12. La puerta esta en el hueco de abajo.
const BackdropInterior HOUSE{
        "Farm/Environment/house_map.png",
        {
                "###########",
                "###########",
                "###########",
                "###########",
                "#.........#",
                "#.........#",
                "#.........#",
                "#.........#",
                "#.........#",
                "#.........#",
                "##..#######",
                "##..#######",
        },
        2, 11};

// comunity_center_map.png (3x, baldosas de 48 px): 19x21. La puerta va abajo al centro.
const BackdropInterior COMMUNITY_CENTER{
        "Market/Community Center/comunity_center_map.png",
        {
                "###################",
                "###################",
                "###################",
                "###################",
                "###################",
                "##...............##",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "#.................#",
                "###################",
        },
        9, 20};
}  // namespace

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
    if (id == MARKET_ZONE_ID)
        return make_backdrop_interior(id, PIERRE_STORE);
    if (id == HOME_ZONE_ID)
        return make_backdrop_interior(id, HOUSE);
    if (id == COMMUNITY_CENTER_ZONE_ID)
        return make_backdrop_interior(id, COMMUNITY_CENTER);
    Zone interior(id, ZoneKind::Interior, 16, 12, catalog.default_ground_for(ZoneKind::Interior));
    interior.set_spawn(interior.get_cols() / 2, interior.get_rows() / 2);
    return interior;
}

Zone WorldTemplate::make_backdrop_interior(const std::string& id,
                                           const BackdropInterior& layout) const {
    const int cols = static_cast<int>(std::string(layout.floor.front()).size());
    const int rows = static_cast<int>(layout.floor.size());
    Zone zone(id, ZoneKind::Interior, cols, rows, catalog.default_ground_for(ZoneKind::Interior));
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            if (layout.floor[y][x] == '#')
                zone.set_ground(x, y, DARKNESS_TILE);
        }
    }
    zone.set_backdrop(layout.image);
    zone.set_door(layout.door_x, layout.door_y);
    zone.set_spawn(layout.door_x, layout.door_y - 1);
    return zone;
}

Zone WorldTemplate::make_mine(int level) const {
    Zone mine("mine_" + std::to_string(level), ZoneKind::Mine, 25, 20,
              catalog.default_ground_for(ZoneKind::Mine));
    mine.set_level(level);
    mine.set_darkness(level * 8);
    mine.set_spawn(mine.get_cols() / 2, mine.get_rows() / 2);
    return mine;
}
