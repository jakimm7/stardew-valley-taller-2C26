#include "../server_src/game/game_saver.h"

#include <filesystem>

#include <gtest/gtest.h>

TEST(GameSaver, GuardaYCargaTodaLaPartida) {
    const SaveHeader header{.join_code = "test_centro_comunitario",
                            .name = "test",
                            .map_file = "mapa.toml",
                            .multiplayer = false};
    GameSaver saver(header);

    WorldSave state{};
    state.day = 3;
    state.players.push_back(PlayerSave{.name = "Ana",
                                       .skin = {},
                                       .hp = 90,
                                       .energy = 80,
                                       .gold = 500,
                                       .inventory = {},
                                       .max_hp = 125,
                                       .max_energy = 250});
    state.tilled_tiles.push_back(TileSave{.x = 4,
                                          .y = 5,
                                          .seed = 60,
                                          .days_grown = 2,
                                          .watered = true,
                                          .days_dry = 1,
                                          .withered = false,
                                          .water_delay_total = 30,
                                          .days_needing_water = 2,
                                          .days_waiting_harvest = 0,
                                          .waterings_today = 1,
                                          .last_watered_window = 0});
    state.loot.push_back(
            LootSave{.zone = 2, .x = 10, .y = 20, .item_type = 40, .quality = 1, .quantity = 3});
    state.chests.push_back(
            ChestSave{.x = 7, .y = 8, .items = {{.item_id = 41, .quality = 0, .quantity = 2}}});
    state.animals.push_back(AnimalSave{
            .kind = 1, .x = 30, .y = 40, .days_since_product = 1, .product_ready = true});
    state.community_center = {{10, 7, 5, 3}, {1}, {1, 1, 0, 1, 0}};
    state.market = MarketSave{.pending = true, .active = false};
    saver.save(state);

    const std::optional<WorldSave> loaded = saver.load();
    std::filesystem::remove(GameSaver::path_for(header.join_code));

    ASSERT_TRUE(loaded);
    EXPECT_EQ(loaded->community_center, state.community_center);
    EXPECT_TRUE(loaded->market.pending);
    EXPECT_FALSE(loaded->market.active);
    ASSERT_EQ(loaded->players.size(), 1u);
    EXPECT_EQ(loaded->players[0].max_hp, 125);
    EXPECT_EQ(loaded->players[0].max_energy, 250);
    EXPECT_EQ(loaded->players[0].gold, 500);
    ASSERT_EQ(loaded->tilled_tiles.size(), 1u);
    EXPECT_EQ(loaded->tilled_tiles[0].seed, 60);
    EXPECT_EQ(loaded->tilled_tiles[0].water_delay_total, 30u);
    EXPECT_EQ(loaded->tilled_tiles[0].last_watered_window, 0);
    ASSERT_EQ(loaded->loot.size(), 1u);
    EXPECT_EQ(loaded->loot[0].quantity, 3);
    ASSERT_EQ(loaded->chests.size(), 1u);
    ASSERT_EQ(loaded->chests[0].items.size(), 1u);
    EXPECT_EQ(loaded->chests[0].items[0].item_id, 41);
    ASSERT_EQ(loaded->animals.size(), 1u);
    EXPECT_TRUE(loaded->animals[0].product_ready);
}
