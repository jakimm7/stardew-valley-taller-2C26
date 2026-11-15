#include "test_connection.h"

#include <utility>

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
