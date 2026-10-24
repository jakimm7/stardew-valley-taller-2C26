#include "game_loop.h"
#include <chrono>
#include <thread>
#define UPDATE_GAME_TICK 1

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

GameLoop::GameLoop(Queue<PlayerOperation>& queue, ClientsManager& monitor, const GameConfig& cfg)
    : command_queue(queue),
      clients_manager(monitor),
      world(cfg),
      ticks_per_second(cfg.ticks_per_second) {}

void GameLoop::run() {
    using namespace std::chrono;

    const auto rate = duration_cast<steady_clock::duration>(
        duration<double>(1.0 / ticks_per_second) );

    auto actual_time = steady_clock::now();

    while (should_keep_running()) {

        process_pending_commands();
        update_game_state(UPDATE_GAME_TICK);
        broadcast_state();

        auto elapsed = steady_clock::now() - actual_time;
        auto rest = rate - elapsed;

        if (rest < steady_clock::duration::zero()) { // si hubo lag
            auto behind = -rest;
            rest = rate - (behind % rate);
            auto lost = behind + rest;
            actual_time += lost;
        }

        std::this_thread::sleep_for(rest);
        actual_time += rate;
    }
}

void GameLoop::process_pending_commands() {
    PlayerOperation cmd;
    while (command_queue.try_pop(cmd)) {
        handle_operation(cmd);
    }
}

void GameLoop::handle_operation(const PlayerOperation& cmd) {
    uint16_t player_id = cmd.player_id;
    const OperationDTO& dto = cmd.dto;

    switch (dto.domain) {
        case MOVEMENT: {
            ServerResponseDTO response = world.move_player(player_id, dto.action);
            clients_monitor.broadcast(response);
            break;
        }
        case MAP: {
            ServerResponseDTO response = world.change_zone(player_id, dto.action);
            clients_monitor.send_to(player_id, response);
            break;
        }
        case SETTINGS: {
            if (dto.action == MULTIPLAYER) {
                ServerResponseDTO response = world.enable_multiplayer(player_id);
                clients_monitor.send_to(player_id, response);
            } else if (dto.action == EXIT_GAME) {
                world.remove_player(player_id);
                clients_monitor.remove_client_queue(player_id);
            }
            break;
        }
    }
}

void GameLoop::broadcast_state() {
    if (world.has_updates()) {
        ServerResponseDTO snapshot = world.build_snapshot();
        clients_monitor.broadcast(snapshot);
    }
}

void GameLoop::update_game_state(int ticks_to_advance) {
    world.update(ticks_to_advance);
}