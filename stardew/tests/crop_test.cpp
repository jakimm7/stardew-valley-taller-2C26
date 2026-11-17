#include "../common_src/protocol_constants.h"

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
