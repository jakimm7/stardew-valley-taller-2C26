#include <map>

#include "../common_src/protocol_constants.h"
#include "../server_src/game/gift_exchange.h"

#include "test_connection.h"

using namespace Protocol_constants;

TEST_F(ProtocolTest, OfrecerRegaloViajaConReceptorYSlot) {
    OperationDTO got = client_to_server(OperationDTO{.domain = INTERACT,
                                                     .action = PLAYER,
                                                     .sub_action = GIFT_OFFER,
                                                     .target_id = 7,
                                                     .sub_target_id = 4});
    EXPECT_EQ(got.domain, INTERACT);
    EXPECT_EQ(got.action, PLAYER);
    EXPECT_EQ(got.sub_action, GIFT_OFFER);
    EXPECT_EQ(got.target_id, 7);
    EXPECT_EQ(got.sub_target_id, 4);
}

TEST_F(ProtocolTest, AceptarRegaloViajaConQuienRegalo) {
    OperationDTO got = client_to_server(OperationDTO{
            .domain = INTERACT, .action = PLAYER, .sub_action = GIFT_ACCEPT, .target_id = 3});
    EXPECT_EQ(got.sub_action, GIFT_ACCEPT);
    EXPECT_EQ(got.target_id, 3);
}

TEST_F(ProtocolTest, RespuestaAlRegaloTraeInventarioYMensaje) {
    std::vector<InventorySlotDTO> inventory(9);
    inventory[4] = {.item_id = ITEM_POTATO, .quality = QUALITY_GOOD, .quantity = 2};
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                               .action = PLAYER,
                                                               .status = STATUS_OK,
                                                               .sub_action = GIFT_ACCEPT,
                                                               .target_id = 3,
                                                               .message = "Recibiste 2 papa",
                                                               .items = inventory});
    EXPECT_EQ(got.domain, INTERACT);
    EXPECT_EQ(got.action, PLAYER);
    EXPECT_EQ(got.status, STATUS_OK);
    EXPECT_EQ(got.sub_action, GIFT_ACCEPT);
    EXPECT_EQ(got.target_id, 3);
    EXPECT_EQ(got.message, "Recibiste 2 papa");
    ASSERT_EQ(got.items.size(), 9u);
    EXPECT_EQ(got.items[4].item_id, ITEM_POTATO);
    EXPECT_EQ(got.items[4].quality, QUALITY_GOOD);
    EXPECT_EQ(got.items[4].quantity, 2);
}

TEST_F(ProtocolTest, OfertaDeRegaloLlegaConQuienYQueItem) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{
            .domain = SERVER_IMPULSE,
            .action = GIFT_OFFERED,
            .actor_id = 5,
            .sender_name = "ana",
            .message = "ana te quiere regalar 3 frutilla (perfecta)",
            .items = {{.item_id = ITEM_STRAWBERRY, .quality = QUALITY_PERFECT, .quantity = 3}}});
    EXPECT_EQ(got.domain, SERVER_IMPULSE);
    EXPECT_EQ(got.action, GIFT_OFFERED);
    EXPECT_EQ(got.actor_id, 5);
    EXPECT_EQ(got.sender_name, "ana");
    EXPECT_EQ(got.message, "ana te quiere regalar 3 frutilla (perfecta)");
    ASSERT_EQ(got.items.size(), 1u);
    EXPECT_EQ(got.items[0].item_id, ITEM_STRAWBERRY);
    EXPECT_EQ(got.items[0].quality, QUALITY_PERFECT);
    EXPECT_EQ(got.items[0].quantity, 3);
}

TEST_F(ProtocolTest, ResultadoDelRegaloLlegaAlOtroJugador) {
    ServerResponseDTO got =
            server_to_client(ServerResponseDTO{.domain = SERVER_IMPULSE,
                                               .action = GIFT_RESULT,
                                               .status = STATUS_ERROR,
                                               .sub_action = GIFT_REJECT,
                                               .sender_name = "beto",
                                               .message = "beto rechazo tu regalo",
                                               .items = std::vector<InventorySlotDTO>(9)});
    EXPECT_EQ(got.action, GIFT_RESULT);
    EXPECT_EQ(got.status, STATUS_ERROR);
    EXPECT_EQ(got.sub_action, GIFT_REJECT);
    EXPECT_EQ(got.sender_name, "beto");
    EXPECT_EQ(got.message, "beto rechazo tu regalo");
    EXPECT_EQ(got.items.size(), 9u);
}

// ---- Logica del servidor (sin red) ----

namespace {
constexpr int TICKS_PER_SECOND = 10;
constexpr uint16_t GIVER = 1;
constexpr uint16_t RECEIVER = 2;
constexpr uint16_t POTATO_SLOT = 4;  // los slots 0 a 3 son las herramientas

class GiftExchangeTest: public ::testing::Test {
protected:
    GiftsConfig config{.range = 64, .offer_seconds = 30};
    GiftExchange gifts{config, TICKS_PER_SECOND};
    std::map<uint16_t, Player> players;

    void SetUp() override {
        players.emplace(GIVER, Player(GIVER, "ana", 0, 100, 100, 100, 100, 0, {}));
        players.emplace(RECEIVER, Player(RECEIVER, "beto", 0, 140, 100, 100, 100, 0, {}));
        players.at(GIVER).get_inventory().add(ITEM_POTATO, QUALITY_EXCELLENT, 3);
    }

    std::vector<GiftDelivery> act(uint16_t actor, uint8_t sub_action, uint16_t target,
                                  uint16_t slot = 0) {
        return gifts.handle(actor,
                            OperationDTO{.domain = INTERACT,
                                         .action = PLAYER,
                                         .sub_action = sub_action,
                                         .target_id = target,
                                         .sub_target_id = slot},
                            players);
    }

    const std::optional<Item>& slot_of(uint16_t player, size_t slot) {
        return players.at(player).get_inventory().get(slot);
    }
};
}  // namespace

TEST_F(GiftExchangeTest, OfrecerAvisaALosDosSinMoverElItem) {
    auto deliveries = act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    ASSERT_EQ(deliveries.size(), 2u);
    EXPECT_EQ(deliveries[0].player_id, GIVER);
    EXPECT_EQ(deliveries[0].response.status, STATUS_OK);
    EXPECT_EQ(deliveries[1].player_id, RECEIVER);
    EXPECT_EQ(deliveries[1].response.action, GIFT_OFFERED);
    EXPECT_EQ(deliveries[1].response.actor_id, GIVER);
    EXPECT_EQ(deliveries[1].response.message, "ana te quiere regalar 3 papa (excelente)");
    ASSERT_TRUE(slot_of(GIVER, POTATO_SLOT).has_value());  // sigue en el inventario
}

TEST_F(GiftExchangeTest, AceptarPasaElItemConSuCalidad) {
    act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    auto deliveries = act(RECEIVER, GIFT_ACCEPT, GIVER);
    ASSERT_EQ(deliveries.size(), 2u);
    EXPECT_EQ(deliveries[0].response.status, STATUS_OK);
    EXPECT_EQ(deliveries[1].player_id, GIVER);
    EXPECT_EQ(deliveries[1].response.action, GIFT_RESULT);
    EXPECT_EQ(deliveries[1].response.sub_action, GIFT_ACCEPT);

    EXPECT_FALSE(slot_of(GIVER, POTATO_SLOT).has_value());
    const auto& received = slot_of(RECEIVER, POTATO_SLOT);
    ASSERT_TRUE(received.has_value());
    EXPECT_EQ(received->type, ITEM_POTATO);
    EXPECT_EQ(received->quality, QUALITY_EXCELLENT);
    EXPECT_EQ(received->quantity, 3);
}

TEST_F(GiftExchangeTest, RechazarDejaTodoComoEstaba) {
    act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    auto deliveries = act(RECEIVER, GIFT_REJECT, GIVER);
    ASSERT_EQ(deliveries.size(), 2u);
    EXPECT_EQ(deliveries[1].response.sub_action, GIFT_REJECT);
    EXPECT_TRUE(slot_of(GIVER, POTATO_SLOT).has_value());
    EXPECT_FALSE(slot_of(RECEIVER, POTATO_SLOT).has_value());
    // Ya no hay nada pendiente
    EXPECT_EQ(act(RECEIVER, GIFT_ACCEPT, GIVER)[0].response.status, STATUS_ERROR);
}

TEST_F(GiftExchangeTest, NoSePuedenRegalarHerramientas) {
    auto deliveries = act(GIVER, GIFT_OFFER, RECEIVER, 0);  // pico
    ASSERT_EQ(deliveries.size(), 1u);
    EXPECT_EQ(deliveries[0].response.status, STATUS_ERROR);
    EXPECT_EQ(deliveries[0].response.message, "Las herramientas y la cama no se pueden regalar");
}

TEST_F(GiftExchangeTest, HayQueEstarCercaYEnLaMismaZona) {
    players.at(RECEIVER).change_zone(1, 140, 100);
    EXPECT_EQ(act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT)[0].response.status, STATUS_ERROR);
    players.at(RECEIVER).change_zone(0, 400, 100);  // misma zona pero lejos
    EXPECT_EQ(act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT)[0].response.status, STATUS_ERROR);
}

TEST_F(GiftExchangeTest, LlegaARegalarSoloCercaYEnLaMismaZona) {
    EXPECT_TRUE(gifts.can_reach(players.at(GIVER), players.at(RECEIVER)));
    players.at(RECEIVER).change_zone(0, 400, 100);
    EXPECT_FALSE(gifts.can_reach(players.at(GIVER), players.at(RECEIVER)));
    players.at(RECEIVER).change_zone(1, 140, 100);
    EXPECT_FALSE(gifts.can_reach(players.at(GIVER), players.at(RECEIVER)));
}

TEST_F(GiftExchangeTest, NoSePuedeRegalarAUnoMismoNiAAlguienDesconectado) {
    EXPECT_EQ(act(GIVER, GIFT_OFFER, GIVER, POTATO_SLOT)[0].response.status, STATUS_ERROR);
    EXPECT_EQ(act(GIVER, GIFT_OFFER, 99, POTATO_SLOT)[0].response.status, STATUS_ERROR);
}

TEST_F(GiftExchangeTest, UnSoloRegaloPendientePorJugador) {
    act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    auto again = act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    ASSERT_EQ(again.size(), 1u);
    EXPECT_EQ(again[0].response.status, STATUS_ERROR);
}

TEST_F(GiftExchangeTest, SiQuienRegalaYaNoTieneElItemSeCancela) {
    act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    players.at(GIVER).get_inventory().remove(POTATO_SLOT, 3);  // lo vendio, por ejemplo
    auto deliveries = act(RECEIVER, GIFT_ACCEPT, GIVER);
    ASSERT_EQ(deliveries.size(), 2u);
    EXPECT_EQ(deliveries[0].response.status, STATUS_ERROR);
    EXPECT_EQ(deliveries[1].response.sub_action, GIFT_CANCELLED);
    EXPECT_FALSE(slot_of(RECEIVER, POTATO_SLOT).has_value());
}

TEST_F(GiftExchangeTest, SinLugarLaOfertaSigueEnPie) {
    Inventory& inventory = players.at(RECEIVER).get_inventory();
    for (size_t slot = 4; slot < inventory.capacity(); slot++)
        inventory.add(ITEM_COAL + static_cast<uint16_t>(slot), QUALITY_BASE, 50);
    act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    auto full = act(RECEIVER, GIFT_ACCEPT, GIVER);
    ASSERT_EQ(full.size(), 1u);
    EXPECT_EQ(full[0].response.message, "No tenes lugar en el inventario para el regalo");

    inventory.remove(8, 50);  // hace lugar y vuelve a aceptar
    EXPECT_EQ(act(RECEIVER, GIFT_ACCEPT, GIVER)[0].response.status, STATUS_OK);
}

TEST_F(GiftExchangeTest, LaOfertaVenceSiNadieResponde) {
    act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    EXPECT_TRUE(gifts.update(30 * TICKS_PER_SECOND - 1, players).empty());
    auto expired = gifts.update(1, players);
    ASSERT_EQ(expired.size(), 2u);
    EXPECT_EQ(expired[0].response.sub_action, GIFT_EXPIRED);
    EXPECT_EQ(expired[1].response.sub_action, GIFT_EXPIRED);
    EXPECT_EQ(act(RECEIVER, GIFT_ACCEPT, GIVER)[0].response.status, STATUS_ERROR);
}

TEST_F(GiftExchangeTest, SiUnoSeVaSeAvisaAlOtro) {
    act(GIVER, GIFT_OFFER, RECEIVER, POTATO_SLOT);
    auto cancelled = gifts.cancel_for(GIVER, players);
    ASSERT_EQ(cancelled.size(), 1u);
    EXPECT_EQ(cancelled[0].player_id, RECEIVER);
    EXPECT_EQ(cancelled[0].response.sub_action, GIFT_CANCELLED);
}
