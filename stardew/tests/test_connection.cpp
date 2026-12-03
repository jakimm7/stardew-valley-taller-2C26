#include "test_connection.h"

#include <utility>

#include "../common_src/protocol_constants.h"

void ProtocolTest::SetUp() {
    // 1. El "servidor" abre el puerto y queda escuchando.
    Socket listener(TEST_PORT);

    // 2. El "cliente" se conecta desde otro hilo (accept() bloquea hasta que alguien se conecte).
    std::thread connector([this]() {
        client = std::make_unique<ClientProtocol>(Socket("localhost", TEST_PORT));
    });

    // 3. El servidor acepta y arma su protocolo con el socket peer.
    server = std::make_unique<ServerProtocol>(listener.accept());
    connector.join();
}

// Manda del cliente y devuelve lo que reconstruye el servidor.
OperationDTO ProtocolTest::client_to_server(const OperationDTO& sent) {
    client->send_operation(sent);
    return server->receive_operation();
}

// Manda del servidor y devuelve lo que reconstruye el cliente.
ServerResponseDTO ProtocolTest::server_to_client(const ServerResponseDTO& sent) {
    server->send_response(sent);
    return client->receive_operation_response();
}

TEST_F(ProtocolTest, RespuestaDeCatalogoIdentificaAlComerciante) {
    ServerResponseDTO sent{};
    sent.domain = Protocol_constants::CHAT;
    sent.action = Protocol_constants::MERCHANT_CHAT;
    sent.status = Protocol_constants::STATUS_OK;
    sent.sub_action = Protocol_constants::MERCHANT_REPLY_CATALOG;
    sent.target_id = 3;
    sent.message = "Hoy vendo: papa";
    const ServerResponseDTO received = server_to_client(sent);
    EXPECT_EQ(received.sub_action, sent.sub_action);
    EXPECT_EQ(received.target_id, sent.target_id);
    EXPECT_EQ(received.message, sent.message);
}

TEST_F(ProtocolTest, ActualizacionDeJugadorIncluyeNombre) {
    EntityDTO player{};
    player.entity_id = 7;
    player.type = Protocol_constants::ENTITY_TYPE_PLAYER;
    player.name = "Luna";
    ServerResponseDTO sent{};
    sent.domain = Protocol_constants::SERVER_IMPULSE;
    sent.action = Protocol_constants::ENTITY_UPDATE;
    sent.entities.push_back(player);

    const ServerResponseDTO received = server_to_client(sent);
    ASSERT_EQ(received.entities.size(), 1u);
    EXPECT_EQ(received.entities[0].name, "Luna");
}

TEST_F(ProtocolTest, AcuseDeChatIncluyeIdDelRemitente) {
    ServerResponseDTO sent{};
    sent.domain = Protocol_constants::CHAT;
    sent.action = Protocol_constants::PLAYER_CHAT;
    sent.status = Protocol_constants::STATUS_OK;
    sent.actor_id = 7;
    sent.message = "Hola";

    const ServerResponseDTO received = server_to_client(sent);
    EXPECT_EQ(received.actor_id, 7);
    EXPECT_EQ(received.message, "Hola");
}

TEST_F(ProtocolTest, FinalDePartidaIncluyeSetsYParticipantes) {
    ServerResponseDTO progress{};
    progress.domain = Protocol_constants::INTERACT;
    progress.action = Protocol_constants::COMMUNITY_CENTER;
    progress.status = Protocol_constants::STATUS_OK;
    progress.sub_action = Protocol_constants::CC_STATUS;
    EXPECT_EQ(server_to_client(progress).action, Protocol_constants::COMMUNITY_CENTER);

    ServerResponseDTO sent{};
    sent.domain = Protocol_constants::SERVER_IMPULSE;
    sent.action = Protocol_constants::CENTER_COMPLETED;
    sent.message = "Centro completado";
    sent.multiplayer = true;
    sent.day = 17;
    sent.participants = {"Ana", "Luis"};
    BundleDTO bundle{};
    bundle.name = "Cultivos";
    bundle.completed = true;
    bundle.entries.push_back(BundleEntryDTO{.item_id = Protocol_constants::ITEM_POTATO,
                                            .label = "Papa",
                                            .donated = 4,
                                            .required = 4});
    sent.bundles.push_back(bundle);

    const ServerResponseDTO received = server_to_client(sent);
    EXPECT_TRUE(received.multiplayer);
    EXPECT_EQ(received.day, 17);
    EXPECT_EQ(received.participants, sent.participants);
    ASSERT_EQ(received.bundles.size(), 1u);
    EXPECT_TRUE(received.bundles[0].completed);
    ASSERT_EQ(received.bundles[0].entries.size(), 1u);
    EXPECT_EQ(received.bundles[0].entries[0].donated, 4);
}
