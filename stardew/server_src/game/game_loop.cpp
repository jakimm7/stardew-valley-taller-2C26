#include "game_loop.h"
#include <chrono>
#include <thread>
#define UPDATE_GAME_TICK 1

#include "../../common_src/protocol_constants.h"

using namespace Protocol_constants;

GameLoop::GameLoop(Queue<PlayerOperation>& queue, int tps):
    command_queue(queue), ticks_per_second(tps), _keep_running(true) {}

void GameLoop::run() {
    using namespace std::chrono;

    const auto rate = duration_cast<steady_clock::duration>(
        duration<double>(1.0 / ticks_per_second) );

    auto actual_time = steady_clock::now();

    while (_keep_running) {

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
        case MOVEMENT:
            world.move_player(player_id, dto.action);
            break;

        case MAP:
            world.change_zone(player_id, dto.action);
            break;

        case INTERACT:
            world.interact(player_id, dto);
            break;

        case CHAT:
            world.process_chat(player_id, dto);
            break;

        case SETTINGS:
            if (dto.action == MULTIPLAYER) {
                world.enable_multiplayer(player_id);
            } else if (dto.action == EXIT_GAME) {
                world.remove_player(player_id);
                clients_manager.remove_client_queue(player_id);
            }
            break;
    }
}

void GameLoop::broadcast_state() {
    ServerResponseDTO snapshot = world.build_snapshot();
    clients_manager.broadcast(snapshot);
}

void GameLoop::update_game_state(int ticks_to_advance) {
    world.update(ticks_to_advance);
}