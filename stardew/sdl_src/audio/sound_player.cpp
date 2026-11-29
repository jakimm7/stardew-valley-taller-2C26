#include "sound_player.h"

std::string SoundPlayer::music_zone_key(const WorldMap& world_map, uint8_t zone_index) {
    if (zone_index >= world_map.zone_count())
        return {};

    const Zone& zone = world_map.get_zone(zone_index);
    if (zone.get_id() == world_map.get_start_zone())
        return "farm";
    if (zone.get_kind() == ZoneKind::Mine)
        return "mine";
    if (zone.get_id() == "market" || zone.get_id() == "town")
        return "market";
    if (zone.get_id() == "home" || zone.get_kind() == ZoneKind::Interior)
        return "home";
    return {};
}

SoundPlayer::SoundPlayer(SoundManager& sound_manager, GameState& game_stat,
                         const WorldMap& world_map):
        sound_manager(sound_manager), game_state(game_stat), world_map(world_map) {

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

    triggers.push_back({[this]() {
                            if (game_state.did_player_cut()) {
                                game_state.clear_cut_flag();
                                return true;
                            }
                            return false;
                        },
                        "cut"});

    triggers.push_back({[this]() {
                            if (game_state.did_player_discover_mineral()) {
                                game_state.clear_discover_mineral_flag();
                                return true;
                            }
                            return false;
                        },
                        "discover_mineral"});
}

void SoundPlayer::update_triggers() {
    for (const auto& trigger: triggers) {
        if (trigger.check_and_clear_condition()) {
            sound_manager.play_sound(trigger.sound_id);
            if (trigger.sound_id == "menu")
                menu_sound_playing = true;
        }
    }
}

void SoundPlayer::update_music() {
    if (game_state.is_endgame_open()) {
        if (!endgame_music_active) {
            sound_manager.stop_music();
            zone_music_playing = false;
            menu_sound_playing = false;
            sound_manager.play_music("endgame", -1);
            endgame_music_active = true;
        }
        return;
    }
    if (endgame_music_active) {
        sound_manager.stop_music();
        endgame_music_active = false;
    }
    if (game_state.is_menu_active()) {
        if (zone_music_playing) {
            sound_manager.stop_music();
            zone_music_playing = false;
        }
        if (!menu_sound_playing) {
            menu_sound_playing = sound_manager.play_music("menu", -1);
        }
    } else if (menu_sound_playing) {
        sound_manager.stop_music();
        menu_sound_playing = false;
    }

    if (game_state.is_chest_active() && !chest_sound_playing) {
        sound_manager.play_sound("open_chest");
        chest_sound_playing = true;
    } else if (chest_sound_playing && !game_state.is_chest_active()) {
        sound_manager.play_sound("close_chest");
        chest_sound_playing = false;
    }

    if (game_state.is_menu_active())
        return;

    // Si el mapa le asigno una musica a la zona, esa gana sobre la de music.toml.
    const uint8_t zone_index = game_state.get_current_zone();
    const std::string map_track =
            zone_index < world_map.zone_count() ? world_map.get_zone(zone_index).get_music() : "";
    const std::string zone =
            map_track.empty() ? music_zone_key(world_map, zone_index) : "map_" + map_track;
    if (zone != current_music_zone) {
        if (zone_music_playing)
            sound_manager.stop_music();
        current_music_zone = zone;
        music_track_index = 0;
        zone_music_playing = false;
    }

    std::vector<std::string> tracks;
    if (map_track.empty()) {
        tracks = sound_manager.get_zone_music(zone);
    } else {
        sound_manager.load_music(zone, "assets/music/" + map_track);  // no recarga si ya esta
        tracks = {zone};
    }
    if (tracks.empty())
        return;

    if (zone_music_playing && !sound_manager.is_music_playing()) {
        zone_music_playing = false;
        music_track_index = (music_track_index + 1) % tracks.size();
    }
    if (!zone_music_playing) {
        zone_music_playing = sound_manager.play_music(tracks[music_track_index]);
        if (!zone_music_playing)
            music_track_index = (music_track_index + 1) % tracks.size();
    }
}

void SoundPlayer::update() {
    update_triggers();
    update_music();
}
