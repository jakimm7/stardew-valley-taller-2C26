#include "game.h"

Game::Game(uint8_t gameID, uint8_t required_players):
        gameID(gameID), required_players(required_players) {}


bool Game::add_player(uint8_t pet) {
    this->players.push_back({pet});
    return this->is_full();
}

bool Game::is_full() const { return this->players.size() >= this->required_players; }

uint8_t Game::get_current_players() const { return this->players.size(); }

uint8_t Game::get_required_players() const { return this->required_players; }

uint8_t Game::get_name() const { return this->gameID; }
