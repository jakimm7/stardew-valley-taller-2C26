//
// Created by lorenzopuchetta on 26/10/26.
//

#ifndef STARDEW_VALLEY_LOBBY_BACKEND_H
#define STARDEW_VALLEY_LOBBY_BACKEND_H
#include <cstdint>
#include <memory>
#include <string>

#include "../../common_src/dtos.h"
#include "../../common_src/world_map.h"
#include "../network/client_protocol.h"

struct JoinResults {
    bool ok = false;
    std::string message;
    uint16_t game_id;
    uint16_t player_id;
    uint8_t map_id;
    std::vector<SkinLayerDTO> skin;
};

class lobby_backend {
private:
    std::unique_ptr<ClientProtocol> protocol;
    WorldMap world_map;

    ServerResponseDTO send_request(const OperationDTO& operation);
    JoinResults to_join_results(const ServerResponseDTO& reply);
    void require_connection() const;

public:
    lobby_backend() = default;
    explicit lobby_backend(std::unique_ptr<ClientProtocol> connected);
    ~lobby_backend() = default;

    lobby_backend(const lobby_backend&) = delete;
    lobby_backend& operator=(const lobby_backend&) = delete;

    void connectToServer(const std::string& ip, const std::string& port);

    std::vector<MapInfoDTO> getMapList();
    std::vector<GameInfoDTO> getRoomList(const std::string& char_name);

    JoinResults createRoom(const std::string& char_name, const std::string& game_name,
                           uint8_t map_id, const std::vector<SkinLayerDTO>& skin);
    JoinResults joinRoom(const std::string& join_code, const std::string& char_name,
                         const std::vector<SkinLayerDTO>& skin);
    JoinResults loadRoom(uint16_t game_id);

    bool isConnected() const;

    std::unique_ptr<ClientProtocol> releaseProtocol();

    WorldMap takeWorldMap();

    void notifyExitClient();

    void disconnect();
};


#endif
