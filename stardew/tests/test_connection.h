#ifndef TEST_CONNECTION_H
#define TEST_CONNECTION_H

#include <memory>
#include <thread>

#include <gtest/gtest.h>

#include "../client_src/network/client_protocol.h"
#include "../common_src/socket.h"
#include "../server_src/network/server_protocol.h"

class ProtocolTest: public ::testing::Test {
protected:
    static constexpr const char* TEST_PORT = "18765";

    std::unique_ptr<ServerProtocol> server;
    std::unique_ptr<ClientProtocol> client;

    void SetUp() override;

    OperationDTO client_to_server(const OperationDTO& sent);

    ServerResponseDTO server_to_client(const ServerResponseDTO& sent);
};

// SkinLayerDTO no tiene operator==, asi que se compara capa por capa.
inline void expect_same_skin(const std::vector<SkinLayerDTO>& expected,
                             const std::vector<SkinLayerDTO>& got) {
    ASSERT_EQ(expected.size(), got.size());
    for (size_t i = 0; i < expected.size(); i++) {
        EXPECT_EQ(expected[i].layer_id, got[i].layer_id) << "capa " << i;
        EXPECT_EQ(expected[i].custo_id, got[i].custo_id) << "capa " << i;
    }
}

#endif
