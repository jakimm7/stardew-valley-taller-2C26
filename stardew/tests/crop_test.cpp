#include "../common_src/protocol_constants.h"
#include "../server_src/game/game_clock.h"
#include "../server_src/game/model/crop.h"
#include "../server_src/game/model/farm_land.h"

#include "test_connection.h"

using namespace Protocol_constants;

TEST_F(ProtocolTest, ParcelaViajaConEstadoYRiego) {
    EntityDTO regada{.entity_id = 0,
                     .type = ENTITY_TYPE_SOIL,
                     .pos_x = 64,
                     .pos_y = 96,
                     .kind = ITEM_POTATO_SEED,
                     .watered = true,
                     .state = CROP_STATE_GROWING};
    EntityDTO seca{.entity_id = 1,
                   .type = ENTITY_TYPE_SOIL,
                   .pos_x = 96,
                   .pos_y = 96,
                   .kind = ITEM_PUMPKIN_SEED,
                   .state = CROP_STATE_WITHERED};

    ServerResponseDTO got = server_to_client(
            ServerResponseDTO{.domain = MAP, .action = 0, .entities = {regada, seca}});

    ASSERT_EQ(got.entities.size(), 2u);
    EXPECT_EQ(got.entities[0].kind, ITEM_POTATO_SEED);
    EXPECT_EQ(got.entities[0].state, CROP_STATE_GROWING);
    EXPECT_TRUE(got.entities[0].watered);
    EXPECT_EQ(got.entities[1].state, CROP_STATE_WITHERED);
    EXPECT_FALSE(got.entities[1].watered);
}

TEST_F(ProtocolTest, CosechaConservaLaCalidadEnElInventario) {
    std::vector<InventorySlotDTO> inventory(9);
    inventory[0] = {.item_id = ITEM_STRAWBERRY, .quality = QUALITY_PERFECT, .quantity = 3};

    ServerResponseDTO got = server_to_client(ServerResponseDTO{
            .domain = INTERACT, .action = INVENTORY, .status = STATUS_OK, .items = inventory});

    ASSERT_EQ(got.items.size(), 9u);
    EXPECT_EQ(got.items[0].quality, QUALITY_PERFECT);
}

// ---- Riegos por dia segun el cultivo (logica del servidor, sin red) ----

namespace {
constexpr uint16_t DAY = GameClock::DAY_MINUTES;

CropsConfig crops_config() {
    CropsConfig cfg{};
    cfg.strawberry_days = 4;
    cfg.spring_onion_days = 2;
    cfg.potato_days = 3;
    cfg.pumpkin_days = 7;
    cfg.strawberry_watering = {.per_day = 2, .skippable = 0};
    cfg.spring_onion_watering = {.per_day = 3, .skippable = 0};
    cfg.potato_watering = {.per_day = 2, .skippable = 1};
    cfg.pumpkin_watering = {.per_day = 1, .skippable = 0};
    cfg.sprout_ratio = 0.5;
    cfg.dry_days_to_wither = 2;
    return cfg;
}

// Riega una vez al principio de cada ventana del dia (`waterings` ventanas).
void water_every_window(Crop& crop, uint8_t waterings) {
    for (uint8_t window = 0; window < waterings; window++) crop.water(window * DAY / waterings);
}
}  // namespace

TEST(CropWatering, CebollaPideAguaTresVecesPorDia) {
    Crop onion = *Crop::from_seed(ITEM_SPRING_ONION_SEED, crops_config());
    EXPECT_TRUE(onion.needs_water(0));
    EXPECT_TRUE(onion.water(0));
    EXPECT_FALSE(onion.water(100));            // misma ventana (6:00 a 12:40): ya regada
    EXPECT_FALSE(onion.needs_water(DAY / 3 - 1));
    EXPECT_TRUE(onion.needs_water(DAY / 3));   // 12:40: vuelve a pedir agua
    EXPECT_TRUE(onion.water(DAY / 3));
    EXPECT_TRUE(onion.water(2 * DAY / 3));
    EXPECT_EQ(onion.get_waterings_today(), 3);
}

TEST(CropWatering, CrecenSoloConTodosLosRiegosDelDia) {
    Crop onion = *Crop::from_seed(ITEM_SPRING_ONION_SEED, crops_config());
    onion.water(0);
    onion.water(DAY / 3);  // le falta el tercer riego
    onion.grow_one_day();
    EXPECT_EQ(onion.get_days_grown(), 0);
    EXPECT_EQ(onion.get_days_dry(), 1);

    water_every_window(onion, 3);
    onion.grow_one_day();
    EXPECT_EQ(onion.get_days_grown(), 1);
    EXPECT_EQ(onion.get_days_dry(), 0);
}

TEST(CropWatering, ElCheatCuentaComoTodosLosRiegosDelDia) {
    Crop strawberry = *Crop::from_seed(ITEM_STRAWBERRY_SEED, crops_config());
    EXPECT_TRUE(strawberry.water_whole_day());
    EXPECT_FALSE(strawberry.water_whole_day());
    EXPECT_FALSE(strawberry.needs_water(0));
    EXPECT_FALSE(strawberry.needs_water(DAY - 1));
    strawberry.grow_one_day();
    EXPECT_EQ(strawberry.get_days_grown(), 1);
    EXPECT_EQ(strawberry.get_days_dry(), 0);
}

TEST(CropWatering, ElCheatSirveDespuesDeUnRiegoAMano) {
    Crop strawberry = *Crop::from_seed(ITEM_STRAWBERRY_SEED, crops_config());
    strawberry.water(0);
    EXPECT_TRUE(strawberry.water_whole_day());
    strawberry.grow_one_day();
    EXPECT_EQ(strawberry.get_days_grown(), 1);
}

TEST(CropWatering, LaPapaToleraSaltearUnRiego) {
    Crop potato = *Crop::from_seed(ITEM_POTATO_SEED, crops_config());
    potato.water(0);  // 1 de 2 riegos
    potato.grow_one_day();
    EXPECT_EQ(potato.get_days_grown(), 1);

    potato.grow_one_day();  // ningun riego: ya no alcanza
    EXPECT_EQ(potato.get_days_grown(), 1);
    EXPECT_EQ(potato.get_days_dry(), 1);
}

TEST(CropWatering, LaCalabazaSeRiegaUnaVezPorDia) {
    Crop pumpkin = *Crop::from_seed(ITEM_PUMPKIN_SEED, crops_config());
    EXPECT_TRUE(pumpkin.water(DAY - 1));  // a ultima hora tambien vale
    EXPECT_FALSE(pumpkin.water(DAY));
    pumpkin.grow_one_day();
    EXPECT_EQ(pumpkin.get_days_grown(), 1);
}

TEST(CropWatering, SinLosRiegosNecesariosSeReseca) {
    Crop strawberry = *Crop::from_seed(ITEM_STRAWBERRY_SEED, crops_config());
    strawberry.water(0);  // 1 de 2, dos dias seguidos
    EXPECT_FALSE(strawberry.grow_one_day());
    strawberry.water(0);
    EXPECT_TRUE(strawberry.grow_one_day());
    EXPECT_TRUE(strawberry.is_withered());
    EXPECT_FALSE(strawberry.needs_water(0));
    EXPECT_FALSE(strawberry.water(0));
}

TEST(CropWatering, MaduraConLosDiasDelEnunciado) {
    struct Case {
        uint16_t seed;
        uint8_t waterings;
        uint16_t days;
    };
    for (const Case& c: {Case{ITEM_STRAWBERRY_SEED, 2, 4}, Case{ITEM_SPRING_ONION_SEED, 3, 2},
                         Case{ITEM_POTATO_SEED, 2, 3}, Case{ITEM_PUMPKIN_SEED, 1, 7}}) {
        Crop crop = *Crop::from_seed(c.seed, crops_config());
        for (uint16_t day = 0; day < c.days; day++) {
            EXPECT_FALSE(crop.is_mature()) << "semilla " << c.seed << " dia " << day;
            water_every_window(crop, c.waterings);
            crop.grow_one_day();
        }
        EXPECT_TRUE(crop.is_mature()) << "semilla " << c.seed;
        EXPECT_FALSE(crop.needs_water(0));  // maduro: ya no pide agua
    }
}

TEST(CropWatering, LaParcelaMandaSiPideAguaEnLaVentanaActual) {
    const CropsConfig cfg = crops_config();
    FarmLand land;
    land.till(0, 0);
    land.plant(0, 0, *Crop::from_seed(ITEM_SPRING_ONION_SEED, cfg));
    EXPECT_EQ(land.thirsty_crops(0), 1);
    EXPECT_FALSE(land.to_entity_dtos(0)[0].watered);

    EXPECT_TRUE(land.water(0, 0, 0));
    EXPECT_EQ(land.thirsty_crops(0), 0);
    EXPECT_TRUE(land.to_entity_dtos(0)[0].watered);

    EXPECT_TRUE(land.window_changed(DAY / 3 - 1, DAY / 3));  // empieza la segunda ventana
    EXPECT_FALSE(land.window_changed(10, 20));
    EXPECT_EQ(land.thirsty_crops(DAY / 3), 1);
    EXPECT_FALSE(land.to_entity_dtos(DAY / 3)[0].watered);
}

TEST(CropWatering, LosRiegosDeHoySobrevivenAlGuardado) {
    const CropsConfig cfg = crops_config();
    FarmLand land;
    land.till(0, 0);
    land.plant(0, 0, *Crop::from_seed(ITEM_SPRING_ONION_SEED, cfg));
    land.water(0, 0, 0);
    land.water(0, 0, DAY / 3);

    FarmLand loaded;
    loaded.load(land.to_save(), cfg);
    const Crop* crop = loaded.crop_at(0, 0);
    ASSERT_NE(crop, nullptr);
    EXPECT_EQ(crop->get_waterings_today(), 2);
    EXPECT_FALSE(crop->needs_water(DAY / 3));  // ya regada en la segunda ventana
    EXPECT_TRUE(crop->needs_water(2 * DAY / 3));
}
