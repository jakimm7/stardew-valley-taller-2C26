#ifndef SOUND_PLAYER_H
#define SOUND_PLAYER_H

#include "../../common_src/dtos.h"
#include "../sdl_wrappers/game_state.h"

#include "sound_manager.h"
class SoundPlayer {
private:
    SoundManager& sound_manager;
    GameState& game_state;
    std::vector<SoundTrigger> triggers;
    bool menu_sound_playing = false;
    bool chest_sound_playing = false;

public:
    SoundPlayer(SoundManager& sound_manager, GameState& game_stat);

    void update();
};

#endif
