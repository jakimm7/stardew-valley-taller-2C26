#ifndef SOUND_PLAYER_H
#define SOUND_PLAYER_H

#include "../sdl_wrappers/game_state.h"

#include "sound_manager.h"

class SoundPlayer {
private:
    SoundManager& sound_manager;
    GameState& game_state;

public:
    SoundPlayer(SoundManager& sound_manager, GameState& game_state);

    void update();
};

#endif
