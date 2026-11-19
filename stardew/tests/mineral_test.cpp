#include "../server_src/game/model/mineral.h"

#include <map>
#include <memory>

#include <gtest/gtest.h>

#include "../common_src/protocol_constants.h"
#include "../server_src/game/model/minerals/coal.h"
#include "../server_src/game/model/minerals/lapislazuli.h"
#include "../server_src/game/model/minerals/silver.h"

using namespace Protocol_constants;

namespace {
MineralsConfig minerals_config() {
    return MineralsConfig{.rocks_per_level = 8,
                          .energy_per_hit = 2,
                          .coal = {.weight = 50, .hits = 2},
                          .lapislazuli = {.weight = 30, .hits = 4},
                          .silver = {.weight = 15, .hits = 6},
                          .gold = {.weight = 5, .hits = 10},
                          .lapislazuli_break_chance = 0.15,
                          .silver_orc_pack_chance = 0.1,
                          .gold_min_level = 5};
}

constexpr int ROLLS = 10000;
}  // namespace

TEST(Mineral, SeRompeConLosGolpesConfigurados) {
    const MineralsConfig cfg = minerals_config();
    Coal coal(0, 3, 64, 96, cfg);
    EXPECT_EQ(coal.get_hits_left(), 2);
    EXPECT_FALSE(coal.hit());
    EXPECT_TRUE(coal.hit());
    EXPECT_TRUE(coal.is_broken());
    EXPECT_FALSE(coal.hit());
}

TEST(Mineral, ElCarbonSiempreDaCarbon) {
    const MineralsConfig cfg = minerals_config();
    std::mt19937 rng(1);
    Coal coal(0, 3, 0, 0, cfg);
    for (int i = 0; i < 100; i++) {
        const std::optional<Item> drop = coal.roll_drop(rng);
        ASSERT_TRUE(drop.has_value());
        EXPECT_EQ(drop->type, ITEM_COAL);
        EXPECT_EQ(drop->quantity, 1);
    }
    EXPECT_FALSE(coal.summons_orc_pack(rng));
}

TEST(Mineral, ElLapislazuliSeRompeCercaDel15PorCiento) {
    const MineralsConfig cfg = minerals_config();
    std::mt19937 rng(2);
    Lapislazuli lapis(0, 3, 0, 0, cfg);
    int broken = 0;
    for (int i = 0; i < ROLLS; i++) {
        const std::optional<Item> drop = lapis.roll_drop(rng);
        if (!drop)
            broken++;
        else
            EXPECT_EQ(drop->type, ITEM_LAPISLAZULI);
    }
    EXPECT_NEAR(broken / double(ROLLS), 0.15, 0.02);
}

TEST(Mineral, LaPlataTraeOrcosCercaDel10PorCiento) {
    const MineralsConfig cfg = minerals_config();
    std::mt19937 rng(3);
    Silver silver(0, 3, 0, 0, cfg);
    int packs = 0;
    for (int i = 0; i < ROLLS; i++) packs += silver.summons_orc_pack(rng) ? 1 : 0;
    EXPECT_NEAR(packs / double(ROLLS), 0.10, 0.02);
    EXPECT_EQ(silver.roll_drop(rng)->type, ITEM_SILVER);
}

TEST(Mineral, NoHayOroAntesDelNivel5) {
    const MineralsConfig cfg = minerals_config();
    std::mt19937 rng(4);
    for (int level = 1; level < 5; level++) {
        for (int i = 0; i < 1000; i++)
            EXPECT_NE(make_random_mineral(0, 3, 0, 0, level, cfg, rng)->item_type(), ITEM_GOLD_ORE);
    }
}

TEST(Mineral, LaFrecuenciaSigueLosPesos) {
    const MineralsConfig cfg = minerals_config();
    std::mt19937 rng(5);
    std::map<uint16_t, int> count;
    for (int i = 0; i < ROLLS; i++) {
        const auto mineral = make_random_mineral(uint16_t(i), 3, 10, 20, 5, cfg, rng);
        count[mineral->item_type()]++;
        EXPECT_EQ(mineral->get_zone(), 3);
        EXPECT_EQ(mineral->get_x(), 10);
        EXPECT_EQ(mineral->get_y(), 20);
    }
    EXPECT_NEAR(count[ITEM_COAL] / double(ROLLS), 0.50, 0.03);
    EXPECT_NEAR(count[ITEM_LAPISLAZULI] / double(ROLLS), 0.30, 0.03);
    EXPECT_NEAR(count[ITEM_SILVER] / double(ROLLS), 0.15, 0.02);
    EXPECT_NEAR(count[ITEM_GOLD_ORE] / double(ROLLS), 0.05, 0.02);
}

TEST(Mineral, CadaMineralUsaSusGolpes) {
    const MineralsConfig cfg = minerals_config();
    std::mt19937 rng(6);
    const std::map<uint16_t, uint16_t> hits = {
            {ITEM_COAL, 2}, {ITEM_LAPISLAZULI, 4}, {ITEM_SILVER, 6}, {ITEM_GOLD_ORE, 10}};
    for (int i = 0; i < 200; i++) {
        const auto mineral = make_random_mineral(0, 3, 0, 0, 10, cfg, rng);
        EXPECT_EQ(mineral->get_hits_left(), hits.at(mineral->item_type()));
    }
}
