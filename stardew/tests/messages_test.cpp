#include <string>
#include <vector>

#include "../common_src/protocol_constants.h"

#include "test_connection.h"

using namespace Protocol_constants;

// Cada test manda su mensaje y despues un centinela: si el mensaje dejo bytes de mas o de menos
// en el socket, el centinela llega corrido y el test falla.
class MessagesTest: public ProtocolTest {
protected:
    void expect_server_stream_ok() {
        ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = SERVER_IMPULSE,
                                                                   .action = TIME_UPDATE,
                                                                   .day = 4321,
                                                                   .hour = 13,
                                                                   .minute = 37});
        EXPECT_EQ(got.domain, SERVER_IMPULSE) << "el mensaje anterior desincronizo el stream";
        EXPECT_EQ(got.action, TIME_UPDATE);
        EXPECT_EQ(got.day, 4321);
        EXPECT_EQ(got.hour, 13);
        EXPECT_EQ(got.minute, 37);
    }

    void expect_client_stream_ok() {
        OperationDTO got = client_to_server(OperationDTO{
                .domain = CHAT, .action = MERCHANT_CHAT, .target_id = 777, .message = "fin"});
        EXPECT_EQ(got.domain, CHAT) << "el mensaje anterior desincronizo el stream";
        EXPECT_EQ(got.action, MERCHANT_CHAT);
        EXPECT_EQ(got.target_id, 777);
        EXPECT_EQ(got.message, "fin");
    }
};

static void expect_same_items(const std::vector<InventorySlotDTO>& expected,
                              const std::vector<InventorySlotDTO>& got) {
    ASSERT_EQ(expected.size(), got.size());
    for (size_t i = 0; i < expected.size(); i++) {
        EXPECT_EQ(expected[i].item_id, got[i].item_id) << "slot " << i;
        EXPECT_EQ(expected[i].quality, got[i].quality) << "slot " << i;
        EXPECT_EQ(expected[i].quantity, got[i].quantity) << "slot " << i;
    }
}

static const std::vector<InventorySlotDTO> SAMPLE_ITEMS = {
        {.item_id = 501, .quality = 3, .quantity = 17},
        {.item_id = 0, .quality = 0, .quantity = 0},
        {.item_id = 65000, .quality = 1, .quantity = 255}};

// ---------------------------------------------------------------- servidor -> cliente

TEST_F(MessagesTest, MovimientoRespuestaEnLasCuatroDirecciones) {
    for (uint8_t dir: {UP, DOWN, RIGHT, LEFT}) {
        ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = MOVEMENT,
                                                                   .action = dir,
                                                                   .status = STATUS_OK,
                                                                   .pos_x = 1234,
                                                                   .pos_y = 4321,
                                                                   .energy = 77});
        EXPECT_EQ(got.domain, MOVEMENT);
        EXPECT_EQ(got.action, dir);
        EXPECT_EQ(got.status, STATUS_OK);
        EXPECT_EQ(got.pos_x, 1234);
        EXPECT_EQ(got.pos_y, 4321);
        EXPECT_EQ(got.energy, 77);
    }
    expect_server_stream_ok();
}

TEST_F(MessagesTest, SnapshotDeZonaConTodosLosTiposDeEntidad) {
    EntityDTO player{.entity_id = 1,
                     .type = ENTITY_TYPE_PLAYER,
                     .pos_x = 10,
                     .pos_y = 20,
                     .direction = LEFT,
                     .hp = 90,
                     .energy = 80,
                     .max_hp = 100,
                     .max_energy = 120,
                     .state = ENTITY_STATE_IDLE,
                     .gold = 300,
                     .skin = {}};
    for (uint8_t i = 0; i < SKIN_LAYER_COUNT; i++)
        player.skin.push_back({.layer_id = i, .custo_id = static_cast<uint16_t>(900 + i)});
    EntityDTO bed{.entity_id = 2,
                  .type = ENTITY_TYPE_BED,
                  .pos_x = 30,
                  .pos_y = 40,
                  .width = 64,
                  .height = 96};
    EntityDTO monster{.entity_id = 3,
                      .type = ENTITY_TYPE_MONSTER,
                      .pos_x = 50,
                      .pos_y = 60,
                      .kind = MONSTER_VAMPIRE_MALE,
                      .hp = 33};
    EntityDTO soil{.entity_id = 4,
                   .type = ENTITY_TYPE_SOIL,
                   .pos_x = 70,
                   .pos_y = 80,
                   .kind = 2,
                   .watered = true,
                   .state = CROP_STATE_GROWING};
    EntityDTO animal{.entity_id = 5,
                     .type = ENTITY_TYPE_ANIMAL,
                     .pos_x = 90,
                     .pos_y = 100,
                     .kind = ANIMAL_CHICKEN,
                     .state = ANIMAL_STATE_READY};
    EntityDTO rock{.entity_id = 6,
                   .type = ENTITY_TYPE_ROCK,
                   .pos_x = 110,
                   .pos_y = 120,
                   .kind = MINERAL_GOLD,
                   .hp = 2,
                   .max_hp = 5};
    EntityDTO npc{.entity_id = NPC_ROBIN, .type = ENTITY_TYPE_NPC, .pos_x = 130, .pos_y = 140};
    EntityDTO chest{.entity_id = 8, .type = ENTITY_TYPE_CHEST, .pos_x = 150, .pos_y = 160};
    EntityDTO table{.entity_id = 9,
                    .type = ENTITY_TYPE_FURNITURE,
                    .pos_x = 64,
                    .pos_y = 96,
                    .width = 64,
                    .height = 64,
                    .kind = ITEM_TABLE};
    EntityDTO trap{.entity_id = 10,
                   .type = ENTITY_TYPE_TRAP,
                   .pos_x = 32,
                   .pos_y = 64,
                   .width = 32,
                   .kind = TRAP_FLAMETHROWER,
                   .direction = LEFT,
                   .state = TRAP_ACTIVE};
    std::vector<EntityDTO> sent_entities = {player, bed, monster, soil,  animal,
                                            rock,   npc, chest,   table, trap};

    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = MAP,
                                                               .action = 5,
                                                               .hp = 91,
                                                               .energy = 81,
                                                               .gold = 301,
                                                               .entities = sent_entities,
                                                               .items = SAMPLE_ITEMS});
    EXPECT_EQ(got.domain, MAP);
    EXPECT_EQ(got.action, 5);
    EXPECT_EQ(got.hp, 91);
    EXPECT_EQ(got.energy, 81);
    EXPECT_EQ(got.gold, 301);
    expect_same_items(SAMPLE_ITEMS, got.items);
    ASSERT_EQ(got.entities.size(), sent_entities.size());
    for (size_t i = 0; i < sent_entities.size(); i++) {
        const EntityDTO& e = sent_entities[i];
        const EntityDTO& g = got.entities[i];
        SCOPED_TRACE("entidad de tipo " + std::to_string(e.type));
        EXPECT_EQ(g.entity_id, e.entity_id);
        EXPECT_EQ(g.type, e.type);
        EXPECT_EQ(g.pos_x, e.pos_x);
        EXPECT_EQ(g.pos_y, e.pos_y);
        EXPECT_EQ(g.width, e.width);
        EXPECT_EQ(g.height, e.height);
        EXPECT_EQ(g.kind, e.kind);
        EXPECT_EQ(g.watered, e.watered);
        EXPECT_EQ(g.direction, e.direction);
        EXPECT_EQ(g.state, e.state);
        EXPECT_EQ(g.hp, e.hp);
        EXPECT_EQ(g.energy, e.energy);
        EXPECT_EQ(g.max_hp, e.max_hp);
        EXPECT_EQ(g.max_energy, e.max_energy);
        EXPECT_EQ(g.gold, e.gold);
        expect_same_skin(e.skin, g.skin);
    }
    expect_server_stream_ok();
}

TEST_F(MessagesTest, EntityUpdateNoMandaLaSkin) {
    EntityDTO player{.entity_id = 1,
                     .type = ENTITY_TYPE_PLAYER,
                     .pos_x = 10,
                     .pos_y = 20,
                     .hp = 50,
                     .max_hp = 100,
                     .max_energy = 100,
                     .skin = {{.layer_id = 0, .custo_id = 9}}};
    ServerResponseDTO got = server_to_client(ServerResponseDTO{
            .domain = SERVER_IMPULSE, .action = ENTITY_UPDATE, .entities = {player}});
    EXPECT_EQ(got.action, ENTITY_UPDATE);
    ASSERT_EQ(got.entities.size(), 1u);
    EXPECT_EQ(got.entities[0].pos_x, 10);
    EXPECT_EQ(got.entities[0].hp, 50);
    EXPECT_TRUE(got.entities[0].skin.empty());
    expect_server_stream_ok();
}

TEST_F(MessagesTest, TimeUpdate) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{
            .domain = SERVER_IMPULSE, .action = TIME_UPDATE, .day = 28, .hour = 23, .minute = 59});
    EXPECT_EQ(got.action, TIME_UPDATE);
    EXPECT_EQ(got.day, 28);
    EXPECT_EQ(got.hour, 23);
    EXPECT_EQ(got.minute, 59);
    expect_server_stream_ok();
}

TEST_F(MessagesTest, HintUpdate) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{
            .domain = SERVER_IMPULSE, .action = HINT_UPDATE, .sub_action = HINT_OPEN_GOLD_CHEST});
    EXPECT_EQ(got.domain, SERVER_IMPULSE);
    EXPECT_EQ(got.action, HINT_UPDATE);
    EXPECT_EQ(got.sub_action, HINT_OPEN_GOLD_CHEST);
    expect_server_stream_ok();
}

TEST_F(MessagesTest, StatsUpdate) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = SERVER_IMPULSE,
                                                               .action = STATS_UPDATE,
                                                               .actor_id = 3,
                                                               .hp = 3000,
                                                               .energy = 7,
                                                               .gold = 65535,
                                                               .unconscious = true});
    EXPECT_EQ(got.action, STATS_UPDATE);
    EXPECT_EQ(got.actor_id, 3);
    EXPECT_EQ(got.hp, 3000);
    EXPECT_EQ(got.energy, 7);
    EXPECT_EQ(got.gold, 65535);
    EXPECT_TRUE(got.unconscious);
    expect_server_stream_ok();
}

TEST_F(MessagesTest, ChatUpdate) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = SERVER_IMPULSE,
                                                               .action = CHAT_UPDATE,
                                                               .sub_action = PRIVATE_CHAT,
                                                               .actor_id = 17,
                                                               .sender_name = "dipa",
                                                               .message = "vamos a la mina?"});
    EXPECT_EQ(got.action, CHAT_UPDATE);
    EXPECT_EQ(got.sub_action, PRIVATE_CHAT);
    EXPECT_EQ(got.actor_id, 17);
    EXPECT_EQ(got.sender_name, "dipa");
    EXPECT_EQ(got.message, "vamos a la mina?");
    expect_server_stream_ok();
}

TEST_F(MessagesTest, LootUpdate) {
    std::vector<LootDTO> loot = {
            {.loot_id = 4, .item_id = 300, .quality = 2, .quantity = 5, .pos_x = 640, .pos_y = 480},
            {.loot_id = 9, .item_id = 12, .quality = 0, .quantity = 1, .pos_x = 1, .pos_y = 2}};
    ServerResponseDTO got = server_to_client(
            ServerResponseDTO{.domain = SERVER_IMPULSE, .action = LOOT_UPDATE, .loot = loot});
    EXPECT_EQ(got.action, LOOT_UPDATE);
    ASSERT_EQ(got.loot.size(), loot.size());
    for (size_t i = 0; i < loot.size(); i++) {
        EXPECT_EQ(got.loot[i].loot_id, loot[i].loot_id);
        EXPECT_EQ(got.loot[i].item_id, loot[i].item_id);
        EXPECT_EQ(got.loot[i].quality, loot[i].quality);
        EXPECT_EQ(got.loot[i].quantity, loot[i].quantity);
        EXPECT_EQ(got.loot[i].pos_x, loot[i].pos_x);
        EXPECT_EQ(got.loot[i].pos_y, loot[i].pos_y);
    }
    expect_server_stream_ok();
}

TEST_F(MessagesTest, SaludoDelMercader) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                               .action = MERCHANT,
                                                               .target_id = NPC_CLINT,
                                                               .sender_name = "Clint",
                                                               .message = "Hola\n/vender oro 1"});
    EXPECT_EQ(got.action, MERCHANT);
    EXPECT_EQ(got.target_id, NPC_CLINT);
    EXPECT_EQ(got.sender_name, "Clint");
    EXPECT_EQ(got.message, "Hola\n/vender oro 1");
    expect_server_stream_ok();
}

TEST_F(MessagesTest, RespuestaDeLaCama) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{
            .domain = INTERACT, .action = BED, .status = STATUS_ERROR, .message = "Es temprano"});
    EXPECT_EQ(got.action, BED);
    EXPECT_EQ(got.status, STATUS_ERROR);
    EXPECT_EQ(got.message, "Es temprano");
    expect_server_stream_ok();
}

TEST_F(MessagesTest, RespuestaDeInventarioConObjetoYConMueble) {
    ServerResponseDTO object = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                                  .action = INVENTORY,
                                                                  .status = STATUS_OK,
                                                                  .sub_action = OBJECT,
                                                                  .target_id = 4,
                                                                  .pos_x = 999,
                                                                  .message = "Usaste algo",
                                                                  .items = SAMPLE_ITEMS});
    EXPECT_EQ(object.sub_action, OBJECT);
    EXPECT_EQ(object.target_id, 4);
    EXPECT_EQ(object.pos_x, 0) << "un OBJECT no manda posicion";
    expect_same_items(SAMPLE_ITEMS, object.items);
    EXPECT_EQ(object.message, "Usaste algo");

    ServerResponseDTO furniture = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                                     .action = INVENTORY,
                                                                     .status = STATUS_OK,
                                                                     .sub_action = FURNITURE,
                                                                     .target_id = 2,
                                                                     .pos_x = 320,
                                                                     .pos_y = 160,
                                                                     .message = "Pusiste la cama",
                                                                     .items = SAMPLE_ITEMS});
    EXPECT_EQ(furniture.sub_action, FURNITURE);
    EXPECT_EQ(furniture.pos_x, 320);
    EXPECT_EQ(furniture.pos_y, 160);
    expect_same_items(SAMPLE_ITEMS, furniture.items);
    EXPECT_EQ(furniture.message, "Pusiste la cama");
    expect_server_stream_ok();
}

TEST_F(MessagesTest, RespuestaDelCentroComunitario) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                               .action = COMMUNITY_CENTER,
                                                               .status = STATUS_OK,
                                                               .sub_action = CC_DONATE_ITEM,
                                                               .gold = 1234,
                                                               .message = "Set completo",
                                                               .items = SAMPLE_ITEMS});
    EXPECT_EQ(got.action, COMMUNITY_CENTER);
    EXPECT_EQ(got.status, STATUS_OK);
    EXPECT_EQ(got.sub_action, CC_DONATE_ITEM);
    EXPECT_EQ(got.gold, 1234);
    expect_same_items(SAMPLE_ITEMS, got.items);
    EXPECT_EQ(got.message, "Set completo");
    expect_server_stream_ok();
}

TEST_F(MessagesTest, RespuestaAlChatDeJugador) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = CHAT,
                                                               .action = PLAYER_CHAT,
                                                               .status = STATUS_OK,
                                                               .sub_action = PRIVATE_CHAT,
                                                               .actor_id = 12,
                                                               .receiver_name = "dipa",
                                                               .message = "hola"});
    EXPECT_EQ(got.action, PLAYER_CHAT);
    EXPECT_EQ(got.status, STATUS_OK);
    EXPECT_EQ(got.sub_action, PRIVATE_CHAT);
    EXPECT_EQ(got.actor_id, 12);
    EXPECT_EQ(got.receiver_name, "dipa");
    EXPECT_EQ(got.message, "hola");
    expect_server_stream_ok();
}

TEST_F(MessagesTest, RespuestaDelMercaderPorChat) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = CHAT,
                                                               .action = MERCHANT_CHAT,
                                                               .status = STATUS_OK,
                                                               .target_id = NPC_PIERRE,
                                                               .gold = 4321,
                                                               .message = "Gracias",
                                                               .items = SAMPLE_ITEMS});
    EXPECT_EQ(got.action, MERCHANT_CHAT);
    EXPECT_EQ(got.status, STATUS_OK);
    EXPECT_EQ(got.target_id, NPC_PIERRE);
    EXPECT_EQ(got.gold, 4321);
    EXPECT_EQ(got.message, "Gracias");
    expect_same_items(SAMPLE_ITEMS, got.items);
    expect_server_stream_ok();
}

TEST_F(MessagesTest, RespuestasDeSettings) {
    ServerResponseDTO multi = server_to_client(ServerResponseDTO{
            .domain = SETTINGS, .action = MULTIPLAYER, .status = STATUS_OK, .join_code = "AB3XYZ"});
    EXPECT_EQ(multi.action, MULTIPLAYER);
    EXPECT_EQ(multi.status, STATUS_OK);
    EXPECT_EQ(multi.join_code, "AB3XYZ");

    ServerResponseDTO exit = server_to_client(
            ServerResponseDTO{.domain = SETTINGS, .action = EXIT_GAME, .status = STATUS_OK});
    EXPECT_EQ(exit.action, EXIT_GAME);
    EXPECT_EQ(exit.status, STATUS_OK);
    expect_server_stream_ok();
}

TEST_F(MessagesTest, RespuestaDeMueble) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                               .action = DECORATION,
                                                               .status = STATUS_OK,
                                                               .sub_action = DECORATION_PICK_UP,
                                                               .target_id = 12,
                                                               .message = "Guardaste mesa",
                                                               .items = SAMPLE_ITEMS});
    EXPECT_EQ(got.action, DECORATION);
    EXPECT_EQ(got.status, STATUS_OK);
    EXPECT_EQ(got.sub_action, DECORATION_PICK_UP);
    EXPECT_EQ(got.target_id, 12);
    EXPECT_EQ(got.message, "Guardaste mesa");
    expect_same_items(SAMPLE_ITEMS, got.items);
    expect_server_stream_ok();
}

// ---------------------------------------------------------------- cliente -> servidor

TEST_F(MessagesTest, MovimientoEnTodasLasDirecciones) {
    for (uint8_t dir: {UP, DOWN, RIGHT, LEFT, STOP}) {
        OperationDTO got = client_to_server(OperationDTO{.domain = MOVEMENT, .action = dir});
        EXPECT_EQ(got.domain, MOVEMENT);
        EXPECT_EQ(got.action, dir);
    }
    expect_client_stream_ok();
}

TEST_F(MessagesTest, AbrirYCerrarElMapa) {
    for (uint8_t place: {OPEN_WORLD_MAP, CLOSE_WORLD_MAP}) {
        OperationDTO got = client_to_server(OperationDTO{.domain = MAP, .action = place});
        EXPECT_EQ(got.domain, MAP);
        EXPECT_EQ(got.action, place);
    }
    expect_client_stream_ok();
}

TEST_F(MessagesTest, HablarConMercaderYDormir) {
    OperationDTO merchant = client_to_server(
            OperationDTO{.domain = INTERACT, .action = MERCHANT, .target_id = NPC_MARNIE});
    EXPECT_EQ(merchant.action, MERCHANT);
    EXPECT_EQ(merchant.target_id, NPC_MARNIE);

    OperationDTO bed = client_to_server(OperationDTO{.domain = INTERACT, .action = BED});
    EXPECT_EQ(bed.action, BED);
    expect_client_stream_ok();
}

TEST_F(MessagesTest, CentroComunitario) {
    OperationDTO got = client_to_server(OperationDTO{.domain = INTERACT,
                                                     .action = COMMUNITY_CENTER,
                                                     .sub_action = CC_DONATE_ITEM,
                                                     .target_id = 7});
    EXPECT_EQ(got.action, COMMUNITY_CENTER);
    EXPECT_EQ(got.sub_action, CC_DONATE_ITEM);
    EXPECT_EQ(got.target_id, 7);
    expect_client_stream_ok();
}

TEST_F(MessagesTest, UsarObjetoYColocarMueble) {
    OperationDTO object = client_to_server(OperationDTO{
            .domain = INTERACT, .action = INVENTORY, .sub_action = OBJECT, .target_id = 3});
    EXPECT_EQ(object.sub_action, OBJECT);
    EXPECT_EQ(object.target_id, 3);

    OperationDTO furniture = client_to_server(OperationDTO{.domain = INTERACT,
                                                           .action = INVENTORY,
                                                           .sub_action = FURNITURE,
                                                           .target_id = 1,
                                                           .pos_x = 96,
                                                           .pos_y = 192});
    EXPECT_EQ(furniture.sub_action, FURNITURE);
    EXPECT_EQ(furniture.target_id, 1);
    EXPECT_EQ(furniture.pos_x, 96);
    EXPECT_EQ(furniture.pos_y, 192);
    expect_client_stream_ok();
}

TEST_F(MessagesTest, ChatPublicoPrivadoYConMercader) {
    OperationDTO pub = client_to_server(OperationDTO{.domain = CHAT,
                                                     .action = PLAYER_CHAT,
                                                     .sub_action = PUBLIC_CHAT,
                                                     .message = "hola a todos"});
    EXPECT_EQ(pub.sub_action, PUBLIC_CHAT);
    EXPECT_EQ(pub.message, "hola a todos");
    EXPECT_EQ(pub.target_id, NONE_ID);

    OperationDTO priv = client_to_server(OperationDTO{.domain = CHAT,
                                                      .action = PLAYER_CHAT,
                                                      .sub_action = PRIVATE_CHAT,
                                                      .player_name = "dipa",
                                                      .message = "vamos a las mazmorras?"});
    EXPECT_EQ(priv.sub_action, PRIVATE_CHAT);
    EXPECT_EQ(priv.player_name, "dipa");
    EXPECT_EQ(priv.message, "vamos a las mazmorras?");

    OperationDTO merchant = client_to_server(OperationDTO{.domain = CHAT,
                                                          .action = MERCHANT_CHAT,
                                                          .target_id = NPC_CLINT,
                                                          .message = "vender oro 2"});
    EXPECT_EQ(merchant.action, MERCHANT_CHAT);
    EXPECT_EQ(merchant.target_id, NPC_CLINT);
    EXPECT_EQ(merchant.message, "vender oro 2");
    expect_client_stream_ok();
}

TEST_F(MessagesTest, Settings) {
    for (uint8_t action: {MULTIPLAYER, EXIT_GAME, PAUSE_GAME, RESUME_GAME}) {
        OperationDTO got = client_to_server(OperationDTO{.domain = SETTINGS, .action = action});
        EXPECT_EQ(got.domain, SETTINGS);
        EXPECT_EQ(got.action, action);
    }
    expect_client_stream_ok();
}

TEST_F(MessagesTest, CheatsNoDesincronizan) {
    client_to_server(OperationDTO{.domain = CHEAT, .action = SET_HP, .cheat_amount = 5});
    client_to_server(OperationDTO{.domain = CHEAT, .action = COMPLETE_BUNDLE, .sub_action = 2});
    client_to_server(OperationDTO{.domain = CHEAT, .action = CARE_ALL_CROPS});
    expect_client_stream_ok();
}

TEST_F(MessagesTest, RetirarMoverMuebleYMoverCama) {
    for (uint8_t sub: {DECORATION_PICK_UP, DECORATION_MOVE, BED_MOVE}) {
        OperationDTO got = client_to_server(OperationDTO{.domain = INTERACT,
                                                         .action = DECORATION,
                                                         .sub_action = sub,
                                                         .target_id = 9,
                                                         .pos_x = 320,
                                                         .pos_y = 160});
        EXPECT_EQ(got.action, DECORATION);
        EXPECT_EQ(got.sub_action, sub);
        EXPECT_EQ(got.target_id, 9);
        EXPECT_EQ(got.pos_x, 320);
        EXPECT_EQ(got.pos_y, 160);
    }
    expect_client_stream_ok();
}

TEST_F(ProtocolTest, ClickEnUnWarpViajaConSuId) {
    OperationDTO got =
            client_to_server(OperationDTO{.domain = INTERACT, .action = WARP, .target_id = 3});
    EXPECT_EQ(got.domain, INTERACT);
    EXPECT_EQ(got.action, WARP);
    EXPECT_EQ(got.target_id, 3);
}

TEST_F(ProtocolTest, LasSalidasViajanComoEntidadesDelSnapshot) {
    EntityDTO warp{.entity_id = 2, .type = ENTITY_TYPE_WARP, .pos_x = 64, .pos_y = 96};
    ServerResponseDTO got =
            server_to_client(ServerResponseDTO{.domain = MAP, .action = 0, .entities = {warp}});
    ASSERT_EQ(got.entities.size(), 1u);
    EXPECT_EQ(got.entities[0].type, ENTITY_TYPE_WARP);
    EXPECT_EQ(got.entities[0].entity_id, 2);
    EXPECT_EQ(got.entities[0].pos_x, 64);
    EXPECT_EQ(got.entities[0].pos_y, 96);
}

TEST_F(ProtocolTest, RespuestaDeWarpTraeEstadoYMensaje) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = INTERACT,
                                                               .action = WARP,
                                                               .status = STATUS_ERROR,
                                                               .message = "Tenes que acercarte"});
    EXPECT_EQ(got.action, WARP);
    EXPECT_EQ(got.status, STATUS_ERROR);
    EXPECT_EQ(got.message, "Tenes que acercarte");
}
