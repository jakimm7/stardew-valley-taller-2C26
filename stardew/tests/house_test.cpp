#include "../server_src/game/model/house.h"

#include <gtest/gtest.h>

#include "../common_src/map_constants.h"
#include "../common_src/protocol_constants.h"
#include "../server_src/game/game_saver.h"
#include "../server_src/game/model/decorations.h"
#include "../server_src/game/model/furniture/bed.h"
#include "../server_src/game/player.h"

using namespace Protocol_constants;
using namespace MapConstants;

namespace {
constexpr uint8_t HOME = 3;
constexpr uint8_t FARM = 0;

std::map<uint16_t, FurnitureSize> sample_sizes() {
    return {{ITEM_TABLE, {.width = 2, .height = 2}}, {ITEM_CHAIR, {.width = 1, .height = 1}}};
}

HouseConfig sample_house() {
    HouseConfig cfg{};
    cfg.bed_width = 32;
    cfg.bed_height = 64;
    cfg.beds = {{.x = 0, .y = 0}, {.x = 64, .y = 0}};
    return cfg;
}
}  // namespace

TEST(Decorations, SoloLosItemsDelConfigSonMuebles) {
    Decorations decorations(sample_sizes());
    EXPECT_TRUE(decorations.is_furniture(ITEM_TABLE));
    EXPECT_FALSE(decorations.is_furniture(ITEM_BED));
    EXPECT_FALSE(decorations.is_furniture(ITEM_POTATO));
}

TEST(Decorations, CadaMuebleQuedaEnSuZonaConSuTamanio) {
    Decorations decorations(sample_sizes());
    decorations.add(HOME, ITEM_TABLE, 4 * TILE_SIZE, 3 * TILE_SIZE);
    decorations.add(FARM, ITEM_CHAIR, 0, 0);

    std::vector<EntityDTO> home = decorations.to_entity_dtos(HOME);
    ASSERT_EQ(home.size(), 1u);
    EXPECT_EQ(home[0].type, ENTITY_TYPE_FURNITURE);
    EXPECT_EQ(home[0].kind, ITEM_TABLE);
    EXPECT_EQ(home[0].width, 2 * TILE_SIZE);
    EXPECT_EQ(home[0].height, 2 * TILE_SIZE);
    EXPECT_EQ(decorations.to_entity_dtos(FARM).size(), 1u);
}

TEST(Decorations, SeSuperponenSoloEnLaMismaZona) {
    Decorations decorations(sample_sizes());
    decorations.add(HOME, ITEM_TABLE, 64, 64);  // ocupa (64..128, 64..128)
    EXPECT_TRUE(decorations.overlaps(HOME, 96, 96, 32, 32));
    EXPECT_FALSE(decorations.overlaps(HOME, 128, 64, 32, 32));
    EXPECT_FALSE(decorations.overlaps(FARM, 96, 96, 32, 32));
    EXPECT_FALSE(decorations.overlaps(HOME, 96, 96, 32, 32, uint16_t{0})) << "el que se mueve";
}

TEST(Decorations, LaAlfombraSePisaPeroElRestoBloquea) {
    std::map<uint16_t, FurnitureSize> sizes = sample_sizes();
    sizes[ITEM_RUG] = {.width = 3, .height = 2};
    Decorations decorations(sizes);
    decorations.add(HOME, ITEM_RUG, 0, 0);
    decorations.add(HOME, ITEM_TABLE, 128, 0);
    EXPECT_FALSE(decorations.blocks_walking(HOME, 32, 32, 32, 32));
    EXPECT_TRUE(decorations.overlaps(HOME, 32, 32, 32, 32));
    EXPECT_TRUE(decorations.blocks_walking(HOME, 160, 32, 32, 32));
    EXPECT_FALSE(decorations.blocks_walking(FARM, 160, 32, 32, 32));
}

TEST(Decorations, RetirarYMover) {
    Decorations decorations(sample_sizes());
    decorations.add(HOME, ITEM_CHAIR, 0, 0);
    decorations.add(HOME, ITEM_TABLE, 64, 64);

    decorations.find(0)->move_to(200, 200);
    EXPECT_EQ(decorations.find(0)->get_x(), 200);
    EXPECT_EQ(decorations.remove(1), ITEM_TABLE);
    EXPECT_EQ(decorations.remove(1), std::nullopt);
    EXPECT_EQ(decorations.find(1), nullptr);
    EXPECT_EQ(decorations.to_entity_dtos(HOME).size(), 1u);
}

TEST(Decorations, SeGuardanYSeCarganIgnorandoMueblesQueYaNoExisten) {
    Decorations decorations(sample_sizes());
    decorations.add(HOME, ITEM_TABLE, 128, 96);
    decorations.add(FARM, ITEM_CHAIR, 32, 32);
    std::vector<FurnitureSave> saved = decorations.to_save();
    saved.push_back(FurnitureSave{.zone = HOME, .item_type = ITEM_RUG, .x = 0, .y = 0});

    Decorations loaded(sample_sizes());
    loaded.load(saved);
    ASSERT_EQ(loaded.to_entity_dtos(HOME).size(), 1u);
    EXPECT_EQ(loaded.to_entity_dtos(HOME)[0].pos_x, 128);
    EXPECT_EQ(loaded.to_entity_dtos(FARM).size(), 1u);
}

TEST(HouseBeds, LasCamasDelEditorSeUsanAntesQueLasDelConfig) {
    House house(HOME, sample_house(), {BedPosition{.x = 320, .y = 96}});
    house.assign_bed(1);
    house.assign_bed(2);
    EXPECT_EQ(house.get_bed(1).get_x(), 320);
    EXPECT_EQ(house.get_bed(1).get_y(), 96);
    EXPECT_EQ(house.get_bed(2).get_x(), 0) << "si faltan, siguen las del config";
}

TEST(HouseBeds, LaCamaVuelveDondeLaDejo) {
    House house(HOME, sample_house());
    house.assign_bed(1, BedPosition{.x = 200, .y = 100});
    EXPECT_EQ(house.get_bed(1).get_x(), 200);
    EXPECT_EQ(house.get_bed(1).get_y(), 100);
}

TEST(HouseBeds, SiSuLugarEstaOcupadoUsaUnoDelConfig) {
    House house(HOME, sample_house());
    house.assign_bed(1);
    house.assign_bed(2, BedPosition{.x = 0, .y = 0});  // pisa la cama de 1
    EXPECT_EQ(house.get_bed(2).get_x(), 64);
}

TEST(HouseBeds, MoverLaCamaYDetectarSuperposicion) {
    House house(HOME, sample_house());
    house.assign_bed(1);
    EXPECT_TRUE(house.overlaps_bed(0, 32, 32, 32));
    EXPECT_FALSE(house.overlaps_bed(0, 32, 32, 32, uint16_t{1})) << "su propia cama no cuenta";

    house.move_bed(1, 256, 160);
    EXPECT_EQ(house.get_bed(1).get_x(), 256);
    EXPECT_FALSE(house.overlaps_bed(0, 32, 32, 32));
    EXPECT_TRUE(house.overlaps_bed(256, 192, 32, 32));
}

TEST(HouseBeds, ElJugadorEstaEnLaCamaSiLaPisaConLosPies) {
    const Bed bed(1, 100, 100, 32, 64);
    const Player on_bed(1, "ana", HOME, 100, 100 + 64 - PLAYER_HEIGHT, 100, 100, 0, {});
    const Player above(1, "ana", HOME, 100, 100 - PLAYER_HEIGHT, 100, 100, 0, {});
    const Player beside(1, "ana", HOME, 100 + 32, 100, 100, 100, 0, {});
    EXPECT_TRUE(on_bed.is_on(bed));
    EXPECT_FALSE(above.is_on(bed));
    EXPECT_FALSE(beside.is_on(bed));
}
