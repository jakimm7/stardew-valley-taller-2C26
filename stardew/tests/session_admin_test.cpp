#include <string>
#include <vector>

#include "../common_src/protocol_constants.h"
#include "../common_src/protocol_error.h"

#include "test_connection.h"

using namespace Protocol_constants;

static std::vector<SkinLayerDTO> sample_skin() {
    std::vector<SkinLayerDTO> skin;
    for (uint8_t i = 0; i < SKIN_LAYER_COUNT; i++)
        skin.push_back(SkinLayerDTO{.layer_id = i, .custo_id = static_cast<uint16_t>(100 + i)});
    return skin;
}

TEST_F(ProtocolTest, CreateGameLlegaConNombresMapaYSkin) {
    OperationDTO sent{.domain = SESSION_ADMIN,
                      .action = CREATE_GAME,
                      .game_name = "granja",
                      .player_name = "santi",
                      .map_id = 3,
                      .skin = sample_skin()};

    OperationDTO got = client_to_server(sent);

    EXPECT_EQ(got.domain, SESSION_ADMIN);
    EXPECT_EQ(got.action, CREATE_GAME);
    EXPECT_EQ(got.game_name, "granja");
    EXPECT_EQ(got.player_name, "santi");
    EXPECT_EQ(got.map_id, 3);
    expect_same_skin(sent.skin, got.skin);
}

TEST_F(ProtocolTest, JoinGameLlegaConCodigoNombreYSkin) {
    OperationDTO sent{.domain = SESSION_ADMIN,
                      .action = JOIN_GAME,
                      .join_code = "AB12CD",
                      .player_name = "jorge",
                      .skin = sample_skin()};

    OperationDTO got = client_to_server(sent);

    EXPECT_EQ(got.action, JOIN_GAME);
    EXPECT_EQ(got.join_code, "AB12CD");
    EXPECT_EQ(got.player_name, "jorge");
    expect_same_skin(sent.skin, got.skin);
}

TEST_F(ProtocolTest, LoadGameLlegaConElGameId) {
    // 258 = 0x0102: si el uint16 se mandara en el orden de bytes equivocado llegaria 513.
    OperationDTO got = client_to_server(
            OperationDTO{.domain = SESSION_ADMIN, .action = LOAD_GAME, .target_id = 258});

    EXPECT_EQ(got.domain, SESSION_ADMIN);
    EXPECT_EQ(got.action, LOAD_GAME);
    EXPECT_EQ(got.target_id, 258);
}

TEST_F(ProtocolTest, ListGamesLlegaConElNombreDelJugador) {
    OperationDTO got = client_to_server(
            OperationDTO{.domain = SESSION_ADMIN, .action = LIST_GAMES, .player_name = "santi"});

    EXPECT_EQ(got.action, LIST_GAMES);
    EXPECT_EQ(got.player_name, "santi");
}

TEST_F(ProtocolTest, AccionesSinPayloadLleganSoloConDominioYAccion) {
    for (uint8_t action: {LIST_MAPS, EXIT_CLIENT}) {
        OperationDTO got =
                client_to_server(OperationDTO{.domain = SESSION_ADMIN, .action = action});

        EXPECT_EQ(got.domain, SESSION_ADMIN);
        EXPECT_EQ(got.action, action);
    }
}

TEST_F(ProtocolTest, MensajesSeguidosNoSeMezclan) {
    // Si alguna accion leyera un byte de mas o de menos, la segunda llegaria rota.
    client->send_operation(
            OperationDTO{.domain = SESSION_ADMIN, .action = LIST_GAMES, .player_name = "ana"});
    client->send_operation(
            OperationDTO{.domain = SESSION_ADMIN, .action = LOAD_GAME, .target_id = 7});

    OperationDTO first = server->receive_operation();
    OperationDTO second = server->receive_operation();

    EXPECT_EQ(first.action, LIST_GAMES);
    EXPECT_EQ(first.player_name, "ana");
    EXPECT_EQ(second.action, LOAD_GAME);
    EXPECT_EQ(second.target_id, 7);
}

// =====================================================================
// SERVIDOR -> CLIENTE  (ServerResponseDTO)
// Mismo patron pero al reves, con server_to_client.
// =====================================================================

TEST_F(ProtocolTest, CreateGameOkLlegaConIdsSkinYMapa) {
    ServerResponseDTO sent{.domain = SESSION_ADMIN,
                           .action = CREATE_GAME,
                           .status = STATUS_OK,
                           .target_id = 5,  // game_id
                           .actor_id = 2,   // player_id
                           .map_id = 1,
                           .message = "",
                           .skin = sample_skin(),
                           .map_data = "[world]\nname = \"granja\"\n"};

    ServerResponseDTO got = server_to_client(sent);

    EXPECT_EQ(got.domain, SESSION_ADMIN);
    EXPECT_EQ(got.action, CREATE_GAME);
    EXPECT_EQ(got.status, STATUS_OK);
    EXPECT_EQ(got.target_id, 5);
    EXPECT_EQ(got.actor_id, 2);
    EXPECT_EQ(got.map_id, 1);
    expect_same_skin(sent.skin, got.skin);
    EXPECT_EQ(got.map_data, sent.map_data);
}

TEST_F(ProtocolTest, JoinGameErrorLlegaConElMensaje) {
    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = SESSION_ADMIN,
                                                               .action = JOIN_GAME,
                                                               .status = STATUS_ERROR,
                                                               .message = "Codigo invalido"});

    EXPECT_EQ(got.action, JOIN_GAME);
    EXPECT_EQ(got.status, STATUS_ERROR);
    EXPECT_EQ(got.message, "Codigo invalido");
    EXPECT_TRUE(got.map_data.empty());
}

TEST_F(ProtocolTest, MapaGrandeViajaEnteroComoLongString) {
    // Mas de 65535 bytes: no entraria en un string comun (largo u16).
    std::string big_map(70000, 'x');

    ServerResponseDTO got = server_to_client(ServerResponseDTO{.domain = SESSION_ADMIN,
                                                               .action = LOAD_GAME,
                                                               .status = STATUS_OK,
                                                               .skin = sample_skin(),
                                                               .map_data = big_map});

    EXPECT_EQ(got.map_data.size(), big_map.size());
    EXPECT_EQ(got.map_data, big_map);
}

TEST_F(ProtocolTest, ListMapsLlegaConTodosLosMapas) {
    ServerResponseDTO got =
            server_to_client(ServerResponseDTO{.domain = SESSION_ADMIN,
                                               .action = LIST_MAPS,
                                               .maps = {{.map_id = 0, .name = "granja del sur"},
                                                        {.map_id = 1, .name = "pelican_town"}}});

    ASSERT_EQ(got.maps.size(), 2u);
    EXPECT_EQ(got.maps[0].map_id, 0);
    EXPECT_EQ(got.maps[0].name, "granja del sur");
    EXPECT_EQ(got.maps[1].map_id, 1);
    EXPECT_EQ(got.maps[1].name, "pelican_town");
}

TEST_F(ProtocolTest, ListMapsVacioLlegaVacio) {
    ServerResponseDTO got = server_to_client(
            ServerResponseDTO{.domain = SESSION_ADMIN, .action = LIST_MAPS, .maps = {}});

    EXPECT_TRUE(got.maps.empty());
}

TEST_F(ProtocolTest, ListGamesLlegaConDatosDeCadaPartida) {
    GameInfoDTO game{.game_id = 300,
                     .game_name = "casa",
                     .players_count = 2,
                     .char_name = "santi",
                     .skin = sample_skin(),
                     .is_multiplayer = true};

    ServerResponseDTO got = server_to_client(
            ServerResponseDTO{.domain = SESSION_ADMIN, .action = LIST_GAMES, .games = {game}});

    ASSERT_EQ(got.games.size(), 1u);
    EXPECT_EQ(got.games[0].game_id, 300);
    EXPECT_EQ(got.games[0].game_name, "casa");
    EXPECT_EQ(got.games[0].players_count, 2);
    EXPECT_EQ(got.games[0].char_name, "santi");
    expect_same_skin(game.skin, got.games[0].skin);
    EXPECT_TRUE(got.games[0].is_multiplayer);
}

// Al enviar un dominio desconocido, se descarta y lanza una excepción previo a mandarlo
// vía socket
TEST_F(ProtocolTest, UnknownDomainThrows) {
    EXPECT_THROW(client->send_operation(OperationDTO{.domain = 250, .action = 0}), ProtocolError);
}

// Si una excepción de error de protocolo es lanzada, al enviar el siguiente mensaje
// no se corrompe el mismo.
TEST_F(ProtocolTest, NormalFlowAfterProtocolExcepption) {
    EXPECT_THROW(client->send_operation(OperationDTO{.domain = INTERACT, .action = 200}),
                 ProtocolError);

    OperationDTO got =
            client_to_server(OperationDTO{.domain = INTERACT, .action = LOOT, .target_id = 42});
    EXPECT_EQ(got.domain, INTERACT);
    EXPECT_EQ(got.action, LOOT);
    EXPECT_EQ(got.target_id, 42);
}
