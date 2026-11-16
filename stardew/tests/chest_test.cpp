#include <vector>

#include "../common_src/protocol_constants.h"

#include "test_connection.h"

using namespace Protocol_constants;

// =====================================================================
// INTERACT / CHEST: cofres para guardar items
// =====================================================================

TEST_F(ProtocolTest, ChestStoreLlegaConSlotCofreYCantidad) {
    OperationDTO got = client_to_server(OperationDTO{.domain = INTERACT,
                                                     .action = CHEST,
                                                     .sub_action = CHEST_STORE,
                                                     .target_id = 4,       // slot del inventario
                                                     .sub_target_id = 258,  // CHEST_ID
                                                     .moved_quantity = 12});

    EXPECT_EQ(got.domain, INTERACT);
    EXPECT_EQ(got.action, CHEST);
    EXPECT_EQ(got.sub_action, CHEST_STORE);
    EXPECT_EQ(got.target_id, 4);
    EXPECT_EQ(got.sub_target_id, 258);
    EXPECT_EQ(got.moved_quantity, 12);
}

TEST_F(ProtocolTest, ChestOpenYTakeLleganConSuSubAccion) {
    for (uint8_t sub_action: {CHEST_OPEN, CHEST_TAKE}) {
        OperationDTO got = client_to_server(OperationDTO{.domain = INTERACT,
                                                         .action = CHEST,
                                                         .sub_action = sub_action,
                                                         .target_id = 29,
                                                         .sub_target_id = 1});
        EXPECT_EQ(got.sub_action, sub_action);
        EXPECT_EQ(got.target_id, 29);
        EXPECT_EQ(got.sub_target_id, 1);
        EXPECT_EQ(got.moved_quantity, 0);  // 0 = todo el slot
    }
}

TEST_F(ProtocolTest, ChestRespuestaTraeCofreEInventario) {
    std::vector<InventorySlotDTO> chest(30);  // 30 lugares, el primero con 50 papas
    chest[0] = {.item_id = ITEM_POTATO, .quality = QUALITY_BASE, .quantity = 50};
    std::vector<InventorySlotDTO> inventory(9);
    inventory[3] = {.item_id = ITEM_POTATO, .quality = QUALITY_BASE, .quantity = 2};

    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                               .action = CHEST,
                                                               .status = STATUS_OK,
                                                               .sub_action = CHEST_STORE,
                                                               .target_id = 7,
                                                               .items = inventory,
                                                               .chest_items = chest});

    EXPECT_EQ(got.action, CHEST);
    EXPECT_EQ(got.status, STATUS_OK);
    EXPECT_EQ(got.sub_action, CHEST_STORE);
    EXPECT_EQ(got.target_id, 7);
    ASSERT_EQ(got.chest_items.size(), 30u);
    EXPECT_EQ(got.chest_items[0].item_id, ITEM_POTATO);
    EXPECT_EQ(got.chest_items[0].quantity, 50);
    ASSERT_EQ(got.items.size(), 9u);
    EXPECT_EQ(got.items[3].quantity, 2);
}

TEST_F(ProtocolTest, ChestErrorTraeElMensaje) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                               .action = CHEST,
                                                               .status = STATUS_ERROR,
                                                               .sub_action = CHEST_TAKE,
                                                               .message = "No hay ningun cofre cerca"});

    EXPECT_EQ(got.status, STATUS_ERROR);
    EXPECT_EQ(got.message, "No hay ningun cofre cerca");
    EXPECT_TRUE(got.chest_items.empty());
}
