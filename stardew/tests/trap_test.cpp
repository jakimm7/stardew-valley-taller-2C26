#include "../server_src/game/model/trap.h"

#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include "../common_src/map_constants.h"
#include "../common_src/protocol_constants.h"
#include "../common_src/zone.h"
#include "../server_src/game/model/traps/flamethrower_trap.h"
#include "../server_src/game/model/traps/spike_trap.h"
#include "../server_src/game/trap_spawner.h"

using namespace Protocol_constants;
using namespace MapConstants;

namespace {
constexpr int PERIOD = 90;
constexpr int ACTIVE = 30;
constexpr uint16_t DAMAGE = 8;
constexpr uint16_t RANGE = 3;
constexpr int TRAP_TILE_X = 5;
constexpr int TRAP_TILE_Y = 4;

TrapStats stats() {
    return TrapStats{.damage = DAMAGE, .period_ticks = PERIOD, .active_ticks = ACTIVE};
}

uint16_t center_of(int tile) { return static_cast<uint16_t>(tile * TILE_SIZE + TILE_SIZE / 2); }

SpikeTrap spikes() {
    return SpikeTrap(0, 1, TRAP_TILE_X * TILE_SIZE, TRAP_TILE_Y * TILE_SIZE, stats());
}

FlamethrowerTrap flamethrower(uint8_t direction) {
    return FlamethrowerTrap(0, 1, TRAP_TILE_X * TILE_SIZE, TRAP_TILE_Y * TILE_SIZE, stats(),
                            direction, RANGE);
}
}  // namespace

TEST(Trap, SePrendeYApagaSegunElPeriodo) {
    SpikeTrap trap = spikes();
    EXPECT_TRUE(trap.is_active());
    EXPECT_FALSE(trap.advance(ACTIVE - 1));
    EXPECT_TRUE(trap.is_active());
    EXPECT_TRUE(trap.advance(1));
    EXPECT_FALSE(trap.is_active());
    EXPECT_TRUE(trap.advance(PERIOD - ACTIVE));
    EXPECT_TRUE(trap.is_active());
}

TEST(SpikeTrap, PegaSoloEnSuBaldosa) {
    SpikeTrap trap = spikes();
    EXPECT_TRUE(trap.covers(center_of(TRAP_TILE_X), center_of(TRAP_TILE_Y)));
    EXPECT_FALSE(trap.covers(center_of(TRAP_TILE_X + 1), center_of(TRAP_TILE_Y)));
    EXPECT_FALSE(trap.covers(center_of(TRAP_TILE_X), center_of(TRAP_TILE_Y - 1)));
}

TEST(SpikeTrap, PegaUnaVezPorActivacion) {
    SpikeTrap trap = spikes();
    const uint16_t px = center_of(TRAP_TILE_X);
    const uint16_t py = center_of(TRAP_TILE_Y);
    EXPECT_TRUE(trap.try_hit(7, px, py));
    EXPECT_FALSE(trap.try_hit(7, px, py));
    EXPECT_TRUE(trap.try_hit(8, px, py));

    trap.advance(PERIOD);
    EXPECT_FALSE(trap.try_hit(7, px, py));

    trap.advance(ACTIVE);
    trap.advance(PERIOD - ACTIVE);
    EXPECT_TRUE(trap.try_hit(7, px, py));
}

TEST(SpikeTrap, ApagadaNoPega) {
    SpikeTrap trap = spikes();
    trap.advance(ACTIVE);
    EXPECT_FALSE(trap.try_hit(7, center_of(TRAP_TILE_X), center_of(TRAP_TILE_Y)));
}

TEST(FlamethrowerTrap, PegaEnLaFranjaHaciaDondeTira) {
    FlamethrowerTrap trap = flamethrower(RIGHT);
    const uint16_t py = center_of(TRAP_TILE_Y);
    EXPECT_FALSE(trap.covers(center_of(TRAP_TILE_X), py));
    for (int distance = 1; distance <= RANGE; distance++)
        EXPECT_TRUE(trap.covers(center_of(TRAP_TILE_X + distance), py));
    EXPECT_FALSE(trap.covers(center_of(TRAP_TILE_X + RANGE + 1), py));
    EXPECT_FALSE(trap.covers(center_of(TRAP_TILE_X - 1), py));
    EXPECT_FALSE(trap.covers(center_of(TRAP_TILE_X + 1), center_of(TRAP_TILE_Y + 1)));
}

TEST(FlamethrowerTrap, PegaHaciaArriba) {
    FlamethrowerTrap trap = flamethrower(UP);
    const uint16_t px = center_of(TRAP_TILE_X);
    EXPECT_TRUE(trap.covers(px, center_of(TRAP_TILE_Y - 1)));
    EXPECT_TRUE(trap.covers(px, center_of(TRAP_TILE_Y - RANGE)));
    EXPECT_FALSE(trap.covers(px, center_of(TRAP_TILE_Y + 1)));
}

TEST(FlamethrowerTrap, MandaTipoEstadoYDireccion) {
    FlamethrowerTrap trap = flamethrower(LEFT);
    EntityDTO dto = trap.to_entity_dto();
    EXPECT_EQ(dto.type, ENTITY_TYPE_TRAP);
    EXPECT_EQ(dto.kind, TRAP_FLAMETHROWER);
    EXPECT_EQ(dto.state, TRAP_ACTIVE);
    EXPECT_EQ(dto.direction, LEFT);
    EXPECT_EQ(dto.width, RANGE * TILE_SIZE);

    trap.advance(ACTIVE);
    EXPECT_EQ(trap.to_entity_dto().state, TRAP_IDLE);
}

namespace {
constexpr uint8_t LEVEL_ZONE = 3;

TrapsConfig traps_config() {
    return TrapsConfig{
            .spikes = stats(), .flamethrower = stats(), .flamethrower_range_tiles = RANGE};
}

Zone level_with(const std::vector<EntityPlacement>& placements) {
    Zone level("mine_1", ZoneKind::Mine, 10, 8, 1);
    for (const EntityPlacement& placed: placements) level.place_entity(placed);
    return level;
}

std::vector<EntityDTO> spawn_traps(const Zone& level) {
    const TrapsConfig cfg = traps_config();
    TrapSpawner spawner(cfg);
    std::vector<std::unique_ptr<Trap>> traps;
    uint16_t next_id = 0;
    spawner.populate(level, LEVEL_ZONE, next_id, traps);
    std::vector<EntityDTO> dtos;
    for (const auto& trap: traps) dtos.push_back(trap->to_entity_dto());
    return dtos;
}
}  // namespace

TEST(TrapSpawner, ArmaLasTrampasPuestasEnElEditor) {
    const Zone level = level_with(
            {EntityPlacement{.type = "trap_spikes", .id = "trap_spikes_1", .x = 2, .y = 3},
             EntityPlacement{.type = "trap_flamethrower_left", .id = "trap_fl_1", .x = 9, .y = 5}});
    const std::vector<EntityDTO> traps = spawn_traps(level);
    ASSERT_EQ(traps.size(), 2u);

    EXPECT_EQ(traps[0].kind, TRAP_SPIKES);
    EXPECT_EQ(traps[0].pos_x, 2 * TILE_SIZE);
    EXPECT_EQ(traps[0].pos_y, 3 * TILE_SIZE);

    EXPECT_EQ(traps[1].kind, TRAP_FLAMETHROWER);
    EXPECT_EQ(traps[1].direction, LEFT);
    EXPECT_EQ(traps[1].pos_x, 9 * TILE_SIZE);
    EXPECT_EQ(traps[1].pos_y, 5 * TILE_SIZE);
}

TEST(TrapSpawner, CadaLanzallamasTiraParaSuLado) {
    const Zone level = level_with(
            {EntityPlacement{.type = "trap_flamethrower_up", .id = "a", .x = 1, .y = 1},
             EntityPlacement{.type = "trap_flamethrower_down", .id = "b", .x = 2, .y = 1},
             EntityPlacement{.type = "trap_flamethrower_right", .id = "c", .x = 3, .y = 1},
             EntityPlacement{.type = "trap_flamethrower_left", .id = "d", .x = 4, .y = 1}});
    const std::vector<EntityDTO> traps = spawn_traps(level);
    ASSERT_EQ(traps.size(), 4u);
    EXPECT_EQ(traps[0].direction, UP);
    EXPECT_EQ(traps[1].direction, DOWN);
    EXPECT_EQ(traps[2].direction, RIGHT);
    EXPECT_EQ(traps[3].direction, LEFT);
}

TEST(TrapSpawner, IgnoraLasEntidadesQueNoSonTrampas) {
    const Zone level =
            level_with({EntityPlacement{.type = "ladder_down", .id = "ladder_down", .x = 2, .y = 6},
                        EntityPlacement{.type = "npc_pierre", .id = "npc_pierre", .x = 4, .y = 4}});
    EXPECT_TRUE(spawn_traps(level).empty());
}
