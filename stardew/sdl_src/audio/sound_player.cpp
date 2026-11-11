#include "sound_player.h"

SoundPlayer::SoundPlayer(SoundManager& sound_manager, GameState& game_state):
        sound_manager(sound_manager), game_state(game_state) {}

void SoundPlayer::update() {
    if (game_state.did_player_take_damage()) {
        sound_manager.play_sound("player_damage");
        game_state.clear_player_damage_flag();
    }
    if (game_state.did_enemy_take_damage()) {
        sound_manager.play_sound("enemy_damage");
        game_state.clear_enemy_damage_flag();
    }
    if (game_state.did_player_exchange_money()) {
        sound_manager.play_sound("money");
        game_state.clear_money_exchange_flag();
    }
}
