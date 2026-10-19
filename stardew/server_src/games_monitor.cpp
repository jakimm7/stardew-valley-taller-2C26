#include "games_monitor.h"

#include <iostream>

GamesMonitor::GamesMonitor() {}

static void check_and_print_if_full(const Game& game) {
    if (game.is_full()) {
        std::cout << "Partida llena " << game.get_name() << "...\n";
    }
}

uint8_t GamesMonitor::create_game(uint8_t gameID, uint8_t required_players) {
    std::lock_guard<std::mutex> lock(mutex);
    auto [iterator, was_inserted] = games.emplace(gameID, Game(gameID, required_players));

    if (was_inserted) {
        Game& new_game = iterator->second;

        unit8_t pet = 1;
        new_game.add_player(pet);
        check_and_print_if_full(new_game);

        return SUCCESS;
    }
    return FAILURE;
}

uint8_t GamesMonitor::join_game(uint8_t gameID) {
    std::lock_guard<std::mutex> lock(mutex);
    auto looked_game = games.find(gameID);

    if (looked_game != games.end()) {
        Game& game = looked_game->second;

        if (!game.is_full()) {
            unit8_t pet = 1;
            game.add_player(pet);
            check_and_print_if_full(game);
            return SUCCESS;
        }
    }
    return FAILURE;
}
