#include "game_saver.h"

#include <iostream>

void GameSaver::save(const WorldSave& state) {
    //provisorio para q muestre
    last_save = state;
    std::cout << "Guardado dia " << state.day << ": " << state.players.size()
              << " jugadores\n";
}

std::optional<WorldSave> GameSaver::load() const { return last_save; }
