#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <map>

#include "../../common_src/queue.h"
#include "../../common_src/thread.h"
#include "../config/game_config.h"
#include "../game_session/clients_manager.h"
#include "../game_session/player_operation.h"

#include "chat_router.h"
#include "game_saver.h"
#include "game_world.h"
#include "zone_layout.h"

class GameLoop: public Thread {
private:
    Queue<PlayerOperation>& incoming;
    ClientsManager& clients_manager;
    const ZoneLayout& zones;
    const std::map<uint8_t, uint8_t> zone_shortcuts;
    GameWorld world;
    ChatRouter chat_router;
    int ticks_per_second;
    GameSaver& saver;
    bool paused = false;
    std::set<uint16_t> world_map_viewers;
    int tick_since_locations = 0;

    void process_pending_commands();
    void handle_operation(const PlayerOperation& operation);
    void handle_join(uint16_t player_id, const OperationDTO& dto);
    void handle_leave(uint16_t player_id);
    void handle_world_map(uint16_t player_id, uint8_t action);
    void send_players_location();
    // Manda los avisos de regalos que vencieron o se cancelaron.
    void send_gift_notices();
    void send_combat_notices();
    void handle_interact(uint16_t player_id, const OperationDTO& dto);
    void handle_cheat(uint16_t player_id, const OperationDTO& dto);
    // Premios de un bundle recien completado (son para todos) y aviso si se completo el centro.
    void send_bundle_rewards();
    void handle_faint(uint16_t player_id);
    void update_game_state(int ticks_to_advance);
    void handle_new_day();
    bool has_several_players() const;

    void send_to_zone(uint8_t zone, const ServerResponseDTO& dto);
    void send_to_zone_except(uint8_t zone, uint16_t excluded, const ServerResponseDTO& dto);
    void send_zone_snapshots(uint8_t zone);
    void step_player(uint16_t player_id);

public:
    GameLoop(Queue<PlayerOperation>& incoming, ClientsManager& monitor, const GameConfig& cfg,
             GameSaver& saver, const WorldMap& map, const ZoneLayout& zones);
    void load_save(const WorldSave& save);
    void run() override;
};

#endif
