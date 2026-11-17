#include "sound_player.h"

SoundPlayer::SoundPlayer(SoundManager& sound_manager, GameState& game_stat):
        sound_manager(sound_manager), game_state(game_stat) {

    triggers.push_back({[this]() {
                            if (game_state.did_player_take_damage()) {
                                game_state.clear_player_damage_flag();
                                return true;
                            }
                            return false;
                        },
                        "player_damage"});

    triggers.push_back({[this]() {
                            if (game_state.did_enemy_take_damage()) {
                                game_state.clear_enemy_damage_flag();
                                return true;
                            }
                            return false;
                        },
                        "enemy_damage"});

    triggers.push_back({[this]() {
                            if (game_state.did_player_exchange_money()) {
                                game_state.clear_money_exchange_flag();
                                return true;
                            }
                            return false;
                        },
                        "money"});

    triggers.push_back({[this]() {
                            if (game_state.did_player_water()) {
                                game_state.clear_water_flag();
                                return true;
                            }
                            return false;
                        },
                        "water"});

    triggers.push_back({[this]() {
                            if (game_state.did_player_click()) {
                                game_state.clear_click_flag();
                                return true;
                            }
                            return false;
                        },
                        "click"});
    triggers.push_back({[this]() {
                            if (game_state.did_player_pickup_item()) {
                                game_state.clear_pickup_item_flag();
                                return true;
                            }
                            return false;
                        },
                        "pickup_item"});

    triggers.push_back({[this]() {
                            if (game_state.did_player_milk()) {
                                game_state.clear_milk_flag();
                                return true;
                            }
                            return false;
                        },
                        "milk"});
}

void SoundPlayer::update() {
    for (const auto& trigger: triggers) {
        if (trigger.check_and_clear_condition()) {
            sound_manager.play_sound(trigger.sound_id);
            if (trigger.sound_id == "menu")
                menu_sound_playing = true;
        }
    }

    if (game_state.is_menu_active() && !menu_sound_playing) {
        sound_manager.play_sound("menu");
        menu_sound_playing = true;
    } else if (menu_sound_playing && !game_state.is_menu_active()) {
        sound_manager.stop_sound("menu");
        menu_sound_playing = false;
    }

    if (game_state.is_chest_active() && !chest_sound_playing) {
        sound_manager.play_sound("open_chest");
        chest_sound_playing = true;
    } else if (chest_sound_playing && !game_state.is_chest_active()) {
        sound_manager.play_sound("close_chest");
        chest_sound_playing = false;
    }
}
