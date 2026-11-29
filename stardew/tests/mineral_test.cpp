#include "../server_src/game/model/mineral.h"

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <utility>

#include "../common_src/map_constants.h"
#include "../common_src/protocol_constants.h"
#include "../common_src/zone.h"
#include "../server_src/game/level_spawner.h"
#include "../server_src/game/model/minerals/coal.h"
#include "../server_src/game/model/minerals/lapislazuli.h"
#include "../server_src/game/model/minerals/silver.h"
#include "../server_src/game/rock_spawner.h"

#include "test_connection.h"

using namespace Protocol_constants;
using namespace MapConstants;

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

TEST(Mineral, LaPiedraSeMandaComoEntidadRock) {
    const MineralsConfig cfg = minerals_config();
    Lapislazuli lapis(12, 3, 64, 96, cfg);
    lapis.hit();
    const EntityDTO ent = lapis.to_entity_dto();
    EXPECT_EQ(ent.entity_id, 12);
    EXPECT_EQ(ent.type, ENTITY_TYPE_ROCK);
    EXPECT_EQ(ent.kind, MINERAL_LAPISLAZULI);
    EXPECT_EQ(ent.pos_x, 64);
    EXPECT_EQ(ent.pos_y, 96);
    EXPECT_EQ(ent.hp, 3);
    EXPECT_EQ(ent.max_hp, 4);
}

TEST_F(ProtocolTest, PiedraViajaConMineralYGolpesRestantes) {
    EntityDTO rock{.entity_id = 5,
                   .type = ENTITY_TYPE_ROCK,
                   .pos_x = 160,
                   .pos_y = 224,
                   .kind = MINERAL_GOLD,
                   .hp = 7,
                   .max_hp = 10};
    ServerResponseDTO got =
            server_to_client(ServerResponseDTO{.domain = MAP, .action = 0, .entities = {rock}});
    ASSERT_EQ(got.entities.size(), 1u);
    EXPECT_EQ(got.entities[0].entity_id, 5);
    EXPECT_EQ(got.entities[0].type, ENTITY_TYPE_ROCK);
    EXPECT_EQ(got.entities[0].kind, MINERAL_GOLD);
    EXPECT_EQ(got.entities[0].pos_x, 160);
    EXPECT_EQ(got.entities[0].pos_y, 224);
    EXPECT_EQ(got.entities[0].hp, 7);
    EXPECT_EQ(got.entities[0].max_hp, 10);
}

namespace {
Zone mine_level() {
    Zone level("mine_1", ZoneKind::Mine, 10, 8, 1);
    std::vector<uint8_t> collision(10 * 8, 0);
    for (int x = 0; x < 10; x++) collision[x] = 1;  // fila de arriba: pared
    level.set_collision(collision);
    level.place_entity(EntityPlacement{.type = "ladder_down", .id = "ladder_down", .x = 2, .y = 6});
    level.add_warp(Warp{.x = 8, .y = 6, .to_zone = "farm"});
    level.set_spawn(1, 1);
    return level;
}
}  // namespace

TEST(RockSpawner, LlenaElNivelSinPisarParedesEscalerasNiWarps) {
    const MineralsConfig cfg = minerals_config();
    const Zone level = mine_level();
    RockSpawner spawner(cfg);
    for (int seed = 0; seed < 50; seed++) {
        std::mt19937 rng(seed);
        std::vector<std::unique_ptr<Mineral>> rocks;
        uint16_t next_id = 100;
        spawner.populate(level, 3, 0, next_id, rng, rocks);
        ASSERT_EQ(rocks.size(), cfg.rocks_per_level);
        EXPECT_EQ(next_id, 100 + cfg.rocks_per_level);

        std::set<std::pair<int, int>> tiles;
        for (const auto& rock: rocks) {
            const int tx = rock->get_x() / TILE_SIZE;
            const int ty = rock->get_y() / TILE_SIZE;
            EXPECT_EQ(rock->get_zone(), 3);
            EXPECT_TRUE(level.is_walkable(tx, ty));
            EXPECT_FALSE(tx == 2 && ty == 6) << "sobre la escalera";
            EXPECT_FALSE(tx == 8 && ty == 6) << "sobre el warp";
            EXPECT_FALSE(tx == 1 && ty == 1) << "sobre el spawn";
            EXPECT_FALSE(tx == 5 && (ty == 3 || ty == 4)) << "sobre la escalera por defecto";
            EXPECT_TRUE(tiles.insert({tx, ty}).second) << "dos piedras en la misma baldosa";
            EXPECT_NE(rock->item_type(), ITEM_GOLD_ORE);  // nivel 1
        }
    }
}

TEST(RockSpawner, NoTapaLasBaldosasConLoot) {
    const MineralsConfig cfg = minerals_config();
    const Zone level = mine_level();
    RockSpawner spawner(cfg);
    std::set<std::pair<int, int>> blocked;
    for (int x = 0; x < 10; x++) blocked.insert({x, 2});  // una fila entera con loot
    for (int seed = 0; seed < 50; seed++) {
        std::mt19937 rng(seed);
        std::vector<std::unique_ptr<Mineral>> rocks;
        uint16_t next_id = 0;
        spawner.populate(level, 3, 0, next_id, rng, rocks, blocked);
        for (const auto& rock: rocks)
            EXPECT_FALSE(blocked.contains({rock->get_x() / TILE_SIZE, rock->get_y() / TILE_SIZE}));
    }
}

TEST(RockSpawner, ElOroApareceDesdeElNivel5) {
    const MineralsConfig cfg = minerals_config();
    const Zone level = mine_level();
    RockSpawner spawner(cfg);
    std::mt19937 rng(7);
    std::vector<std::unique_ptr<Mineral>> rocks;
    uint16_t next_id = 0;
    for (int i = 0; i < 100; i++) spawner.populate(level, 3, 4, next_id, rng, rocks);
    EXPECT_TRUE(std::any_of(rocks.begin(), rocks.end(),
                            [](const auto& rock) { return rock->item_type() == ITEM_GOLD_ORE; }));
}

TEST(OrcPack, AparecenAlrededorDeLaPiedraEnBaldosasCaminables) {
    EnemiesConfig enemies_cfg{};
    enemies_cfg.orc = {.hp = 60, .damage = 10};
    enemies_cfg.orc_pack_radius = 2;
    const LevelSpawner spawner(enemies_cfg);
    const Zone level = mine_level();
    std::mt19937 rng(8);
    std::vector<std::unique_ptr<Enemy>> enemies;
    uint16_t next_id = 20;
    spawner.spawn_orc_pack(level, 3, 4, 1, 5, next_id, rng, enemies);

    ASSERT_EQ(enemies.size(), 5u);
    EXPECT_EQ(next_id, 25);
    for (const auto& orc: enemies) {
        const EntityDTO ent = orc->to_entity_dto();
        EXPECT_EQ(ent.kind, MONSTER_ORC);
        EXPECT_EQ(ent.hp, 60);
        EXPECT_EQ(orc->get_zone(), 3);
        const int tx = orc->get_x() / TILE_SIZE;
        const int ty = orc->get_y() / TILE_SIZE;
        EXPECT_LE(std::abs(tx - 4), 2);
        EXPECT_LE(std::abs(ty - 1), 2);
        EXPECT_TRUE(level.is_walkable(tx, ty)) << "orco en la pared (" << tx << ", " << ty << ")";
    }
}

TEST(OrcPack, SiNoHayLugarAparecenEnLaPiedra) {
    EnemiesConfig enemies_cfg{};
    enemies_cfg.orc_pack_radius = 2;
    const LevelSpawner spawner(enemies_cfg);
    Zone level("mine_1", ZoneKind::Mine, 3, 3, 1);
    level.set_collision(std::vector<uint8_t>(9, 1));
    std::mt19937 rng(9);
    std::vector<std::unique_ptr<Enemy>> enemies;
    uint16_t next_id = 0;
    spawner.spawn_orc_pack(level, 3, 1, 1, 3, next_id, rng, enemies);
    ASSERT_EQ(enemies.size(), 3u);
    for (const auto& orc: enemies) {
        EXPECT_EQ(orc->get_x(), TILE_SIZE);
        EXPECT_EQ(orc->get_y(), TILE_SIZE);
    }
}

TEST(SafeZone, NoAparecenEnemigosCercaDeLaLlegadaAlNivel) {
    EnemiesConfig enemies_cfg{};
    enemies_cfg.skeleton = {.hp = 30, .damage = 5};
    enemies_cfg.spawn.skeleton = {.base = 20, .per_level = 0};
    enemies_cfg.spawn.safe_radius = 3;
    const LevelSpawner spawner(enemies_cfg);
    const Zone level = mine_level();
    const std::vector<std::pair<int, int>> entrances{{2, 5}};
    for (unsigned seed = 0; seed < 20; seed++) {
        std::mt19937 rng(seed);
        std::vector<std::unique_ptr<Enemy>> enemies;
        uint16_t next_id = 0;
        spawner.populate(level, 3, 0, next_id, rng, enemies, entrances);
        EXPECT_FALSE(enemies.empty());
        for (const auto& enemy: enemies) {
            const int dx = enemy->get_x() / TILE_SIZE - 2;
            const int dy = enemy->get_y() / TILE_SIZE - 5;
            EXPECT_GT(dx * dx + dy * dy, 9) << "enemigo en (" << dx + 2 << ", " << dy + 5 << ")";
        }
    }
}

TEST(SafeZone, UnaPiedraEnLaZonaSeguraNoInvocaOrcosAdentro) {
    EnemiesConfig enemies_cfg{};
    enemies_cfg.orc = {.hp = 60, .damage = 10};
    enemies_cfg.orc_pack_radius = 1;
    enemies_cfg.spawn.safe_radius = 4;
    const LevelSpawner spawner(enemies_cfg);
    const Zone level = mine_level();
    std::mt19937 rng(3);
    std::vector<std::unique_ptr<Enemy>> enemies;
    uint16_t next_id = 0;
    spawner.spawn_orc_pack(level, 3, 4, 4, 5, next_id, rng, enemies, {{4, 4}});
    EXPECT_TRUE(enemies.empty());
}
