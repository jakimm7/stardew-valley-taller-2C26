#include <gtest/gtest.h>

#include "../client_src/chat/chatParser.h"
#include "../common_src/protocol_constants.h"
#include "../server_src/game/player.h"

#include "test_connection.h"

using namespace Protocol_constants;

TEST_F(ProtocolTest, CheatsConCantidadLleganConLaCantidad) {
    for (uint8_t action: {SET_HP, SET_ENERGY, ADD_GOLD, REMOVE_GOLD}) {
        OperationDTO got = client_to_server(
                OperationDTO{.domain = CHEAT, .action = action, .cheat_amount = 60000});
        EXPECT_EQ(got.domain, CHEAT);
        EXPECT_EQ(got.action, action);
        EXPECT_EQ(got.cheat_amount, 60000);
    }
}

TEST_F(ProtocolTest, CheatDeBundleLlegaConElIndice) {
    OperationDTO got = client_to_server(
            OperationDTO{.domain = CHEAT, .action = COMPLETE_BUNDLE, .sub_action = 3});
    EXPECT_EQ(got.action, COMPLETE_BUNDLE);
    EXPECT_EQ(got.sub_action, 3);
}

TEST_F(ProtocolTest, CheatsSinCantidadLleganSoloConLaAccion) {
    for (uint8_t action:
         {COMPLETE_ALL_BUNDLES, COMPLETE_DUNGEON_LVL, CARE_ALL_CROPS, CARE_ALL_ANIMALS}) {
        OperationDTO got = client_to_server(OperationDTO{.domain = CHEAT, .action = action});
        EXPECT_EQ(got.domain, CHEAT);
        EXPECT_EQ(got.action, action);
    }
}

TEST(ChatParserCheats, ComandosConCantidad) {
    auto vida = chatParser::parse("/vida 50");
    ASSERT_TRUE(vida);
    EXPECT_EQ(vida->domain, CHEAT);
    EXPECT_EQ(vida->action, SET_HP);
    EXPECT_EQ(vida->cheat_amount, 50);

    auto energia = chatParser::parse("/energia 0");
    ASSERT_TRUE(energia);
    EXPECT_EQ(energia->action, SET_ENERGY);
    EXPECT_EQ(energia->cheat_amount, 0);

    auto mas_oro = chatParser::parse("/oro 100");
    ASSERT_TRUE(mas_oro);
    EXPECT_EQ(mas_oro->action, ADD_GOLD);
    EXPECT_EQ(mas_oro->cheat_amount, 100);

    auto menos_oro = chatParser::parse("/oro -30");
    ASSERT_TRUE(menos_oro);
    EXPECT_EQ(menos_oro->action, REMOVE_GOLD);
    EXPECT_EQ(menos_oro->cheat_amount, 30);

    auto bundle = chatParser::parse("/bundle 2");
    ASSERT_TRUE(bundle);
    EXPECT_EQ(bundle->action, COMPLETE_BUNDLE);
    EXPECT_EQ(bundle->sub_action, 2);
}

TEST(ChatParserCheats, CantidadesFueraDeRangoSeRecortan) {
    auto vida = chatParser::parse("/vida 999999");
    ASSERT_TRUE(vida);
    EXPECT_EQ(vida->cheat_amount, UINT16_MAX);
}

TEST(ChatParserCheats, ComandosSinCantidad) {
    EXPECT_EQ(chatParser::parse("/bundles")->action, COMPLETE_ALL_BUNDLES);
    EXPECT_EQ(chatParser::parse("/nivel")->action, COMPLETE_DUNGEON_LVL);
    EXPECT_EQ(chatParser::parse("/cultivos")->action, CARE_ALL_CROPS);
    EXPECT_EQ(chatParser::parse("/animales")->action, CARE_ALL_ANIMALS);
}

TEST(ChatParserCheats, ComandosInvalidosNoMandanNada) {
    EXPECT_FALSE(chatParser::parse("/volar"));
    EXPECT_FALSE(chatParser::parse("/vida"));
    EXPECT_FALSE(chatParser::parse("/vida mucha"));
    EXPECT_FALSE(chatParser::parse("/vida -5"));
}

TEST(ChatParserCheats, ConUnMercaderAbiertoLaBarraSigueSiendoComando) {
    auto op = chatParser::parse("/vida 50", uint16_t{4});
    ASSERT_TRUE(op);
    EXPECT_EQ(op->domain, CHAT);
    EXPECT_EQ(op->action, MERCHANT_CHAT);
}

TEST(PlayerCheats, SetearVidaYEnergia) {
    Player player(0, "ana", 0, 0, 0, 100, 100, 0, {});
    player.set_hp(500);
    player.set_energy(0);
    EXPECT_EQ(player.get_hp(), 500);
    EXPECT_EQ(player.get_energy(), 0);
    EXPECT_TRUE(player.is_unconscious());
}

/*
TEST(PlayerCheats, QuitarOroNoBajaDeCero) {
    Player player(0, "ana", 0, 0, 0, 100, 100, 50, {});
    player.remove_gold(20);
    EXPECT_EQ(player.get_gold(), 30);
    player.remove_gold(100);
    EXPECT_EQ(player.get_gold(), 0);
}
*/
