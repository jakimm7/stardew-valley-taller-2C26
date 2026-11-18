#ifndef SOUND_PLAYER_H
#define SOUND_PLAYER_H

#include <string>

#include "../../common_src/dtos.h"
#include "../../common_src/world_map.h"
#include "../sdl_wrappers/game_state.h"

#include "sound_manager.h"

struct SoundTrigger {
    std::function<bool()> check_and_clear_condition;
    std::string sound_id;
};

class SoundPlayer {
private:
    SoundManager& sound_manager;
    GameState& game_state;
    std::vector<SoundTrigger> triggers;
    bool menu_sound_playing = false;
    bool chest_sound_playing = false;
    bool zone_music_playing = false;
    std::string current_music_zone;
    size_t music_track_index = 0;
    const WorldMap& world_map;

public:
    SoundPlayer(SoundManager& sound_manager, GameState& game_stat, const WorldMap& world_map);

    void update();
};

#endif
