#include "game_loop.h"
#include <cmath>
#include <thread>
#define UPDATE_GAME_TICK 1

#include "../../common_src/protocol_constants.h"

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
            rest = rate - (behind % rest);
            auto lost = behind + rest;
            actual_time += lost;
        }

        std::this_thread::sleep_for(rest);
        actual_time += rate;
    }
}

void GameLoop::process_pending_commands() {}

void GameLoop::broadcast_state() {}


void GameLoop::handle_operation(const PlayerOperation& operation);
void GameLoop::update_game_state(int ticks_to_advance);
