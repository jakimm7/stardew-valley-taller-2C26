#include "sound_manager.h"

#include <iostream>

#include <toml++/toml.hpp>

SoundManager::SoundManager():
        mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 4096) {
    load_sound("player_damage", "assets/sfx/ow.wav");
    load_sound("enemy_damage", "assets/sfx/hitEnemy.wav");
    load_sound("money", "assets/sfx/coins.wav");
    load_sound("water", "assets/sfx/wateringCan.wav");
    load_music_config("assets/music/music.toml");
    load_sound("open_chest", "assets/sfx/openChest.wav");
    load_sound("close_chest", "assets/sfx/closeChest.wav");
    load_sound("click", "assets/sfx/button1.wav");
    load_sound("pickup_item", "assets/sfx/itemPickUp.wav");
    load_sound("milk", "assets/sfx/milking.wav");
}

void SoundManager::load_sound(const std::string& id, const std::string& path) {
    if (sounds.find(id) != sounds.end()) {
        return;
    }

    try {
        auto sound_chunk = std::make_shared<SDL2pp::Chunk>(path);
        sounds[id] = sound_chunk;
    } catch (const SDL2pp::Exception& error) {
        std::cerr << "No se pudo cargar el sonido " << id << " (" << path << "): " << error.what()
                  << '\n';
    }
}

void SoundManager::play_sound(const std::string& id, int loops) {
    auto it = sounds.find(id);
    if (it != sounds.end()) {
        stop_sound(id);
        playing_channels[id] = mixer.PlayChannel(-1, *it->second, loops);
    }
}

void SoundManager::stop_sound(const std::string& id) {
    auto channel = playing_channels.find(id);
    if (channel == playing_channels.end())
        return;

    mixer.HaltChannel(channel->second);
    playing_channels.erase(channel);
}

void SoundManager::load_music(const std::string& id, const std::string& path) {
    if (music_tracks.find(id) != music_tracks.end())
        return;

    try {
        music_tracks[id] = std::make_shared<SDL2pp::Music>(path);
    } catch (const SDL2pp::Exception& error) {
        std::cerr << "No se pudo cargar la musica " << id << " (" << path << "): " << error.what()
                  << '\n';
    }
}

void SoundManager::load_music_config(const std::string& path) {
    try {
        const toml::table config = toml::parse_file(path);
        const toml::table* music = config["music"].as_table();
        if (!music)
            throw std::runtime_error("falta la tabla [music]");

        auto load_track = [this](const std::string& id, const toml::node& node) {
            const auto file = node.value<std::string>();
            if (!file || file->empty())
                return;
            constexpr char MUSIC_ASSET_PREFIX[] = "assets/music/";
            const std::string asset_path =
                    file->compare(0, sizeof(MUSIC_ASSET_PREFIX) - 1, MUSIC_ASSET_PREFIX) == 0 ?
                            *file :
                            "assets/music/" + *file;
            load_music(id, asset_path);
        };

        if (const toml::node* menu = (*music)["menu"].node())
            load_track("menu", *menu);

        if (const toml::table* zones = (*music)["zones"].as_table()) {
            for (const auto& [zone_node, tracks_node]: *zones) {
                const std::string zone(zone_node.str());
                const toml::array* tracks = tracks_node.as_array();
                if (!tracks)
                    continue;
                for (size_t index = 0; index < tracks->size(); ++index) {
                    const std::string id = zone + "_" + std::to_string(index);
                    load_track(id, (*tracks)[index]);
                    if (music_tracks.find(id) != music_tracks.end())
                        zone_music[zone].push_back(id);
                }
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "No se pudo cargar la configuracion de musica " << path << ": " << error.what()
                  << '\n';
    }
}


bool SoundManager::play_music(const std::string& id, int loops) {
    auto it = music_tracks.find(id);
    if (it == music_tracks.end())
        return false;
    mixer.PlayMusic(*it->second, loops);
    return true;
}

bool SoundManager::is_music_playing() const { return mixer.IsMusicPlaying(); }

void SoundManager::stop_music() { mixer.HaltMusic(); }

std::vector<std::string> SoundManager::get_zone_music(const std::string& zone) const {
    const auto it = zone_music.find(zone);
    return it == zone_music.end() ? std::vector<std::string>{} : it->second;
}
