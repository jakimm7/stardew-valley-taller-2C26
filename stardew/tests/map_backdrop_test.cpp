#include <filesystem>

#include <gtest/gtest.h>

#include "../common_src/world_map_io.h"

namespace {
WorldMap one_zone_world(const Zone& zone) {
    WorldMap world;
    world.set_name("prueba");
    world.set_start_zone(zone.get_id());
    world.add_zone(zone);
    return world;
}
}  // namespace

TEST(MapBackdrop, ElFondoYLaPuertaSeGuardanYSeCargan) {
    Zone market("market", ZoneKind::Interior, 23, 19, 10);
    market.set_backdrop("Market/World/StradewValley/Map_Pierre's_General_Store.png");
    market.set_door(6, 16);
    const auto path = std::filesystem::temp_directory_path() / "map_backdrop_test.toml";
    WorldMapIO::save(path.string(), one_zone_world(market));

    const WorldMap loaded = WorldMapIO::load(path.string());
    std::filesystem::remove(path);
    const Zone* zone = loaded.find_zone("market");
    ASSERT_NE(zone, nullptr);
    EXPECT_EQ(zone->get_backdrop(), "Market/World/StradewValley/Map_Pierre's_General_Store.png");
    EXPECT_TRUE(zone->has_door());
    EXPECT_EQ(zone->get_door_x(), 6);
    EXPECT_EQ(zone->get_door_y(), 16);
}

TEST(MapBackdrop, UnMapaSinFondoNiPuertaSigueIgual) {
    const auto path = std::filesystem::temp_directory_path() / "map_backdrop_test_vacio.toml";
    WorldMapIO::save(path.string(),
                     one_zone_world(Zone("house", ZoneKind::Interior, 16, 12, 10)));

    const WorldMap loaded = WorldMapIO::load(path.string());
    std::filesystem::remove(path);
    const Zone* zone = loaded.find_zone("house");
    ASSERT_NE(zone, nullptr);
    EXPECT_TRUE(zone->get_backdrop().empty());
    EXPECT_FALSE(zone->has_door());
}
