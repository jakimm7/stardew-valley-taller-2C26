#ifndef GAME_H
#define GAME_H

#include <cstdint>
#include <string>
#include <vector>

struct Player {
    uint8_t pet;
};

class Game {
private:
    unit8_t gameID;
    uint8_t required_players;
    std::vector<Player> players;

public:
    Game(uint8_t gameID, uint8_t required_players);

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    Game(Game&&) = default;
    Game& operator=(Game&&) = default;

    bool add_player(uint8_t pet);

    bool is_full() const;
    uint8_t get_ID() const;
    uint8_t get_current_players() const;
    uint8_t get_required_players() const;

    ~Game() = default;
};

#endif
