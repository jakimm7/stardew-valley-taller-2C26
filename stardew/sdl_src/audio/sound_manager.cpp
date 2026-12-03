#include "sound_manager.h"

#include <algorithm>
#include <iostream>

#include <toml++/toml.hpp>

using namespace SDL_Constants;

constexpr int MIXER_CHUNK_SIZE = 4096;

SoundManager::SoundManager():
        mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, MIXER_CHUNK_SIZE) {
    load_sound("player_damage", "assets/sfx/ow.wav");
    load_sound("enemy_damage", "assets/sfx/hitEnemy.wav");
    load_sound("money", "assets/sfx/coins.wav");
    load_sound("water", "assets/sfx/wateringCan.wav");
    load_sound("till", "assets/sfx/till.wav");
    load_music_config("assets/music/music.toml");
    load_sound("open_chest", "assets/sfx/openChest.wav");
    load_sound("close_chest", "assets/sfx/closeChest.wav");
    load_sound("click", "assets/sfx/button1.wav");
    load_sound("milk", "assets/sfx/milking.wav");
    load_sound("cut", "assets/sfx/cut.wav");
    load_sound("discover_mineral", "assets/sfx/discoverMineral.wav");
    apply_volumes();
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
        const int channel = playing_channels[id];
        mixer.SetVolume(channel, effective_effects_volume());
    }
}

void SoundManager::stop_sound(const std::string& id) {
    auto channel = playing_channels.find(id);
    if (channel == playing_channels.end())
        return;

    if (mixer.IsChannelPlaying(channel->second))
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
        if (const toml::node* endgame = (*music)["endgame"].node())
            load_track("endgame", *endgame);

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

int SoundManager::effective_effects_volume() const {
    return MIX_MAX_VOLUME * master_volume * effects_volume / (MAX_VOLUME * MAX_VOLUME);
}

int SoundManager::effective_music_volume() const {
    return MIX_MAX_VOLUME * master_volume * music_volume / (MAX_VOLUME * MAX_VOLUME);
}

void SoundManager::apply_volumes() {
    mixer.SetMusicVolume(effective_music_volume());
    for (auto channel = playing_channels.begin(); channel != playing_channels.end();) {
        if (!mixer.IsChannelPlaying(channel->second)) {
            channel = playing_channels.erase(channel);
        } else {
            mixer.SetVolume(channel->second, effective_effects_volume());
            ++channel;
        }
    }
}

void SoundManager::adjust_master_volume(int delta) {
    master_volume = std::clamp(master_volume + delta, 0, MAX_VOLUME);
    apply_volumes();
}

void SoundManager::adjust_effects_volume(int delta) {
    effects_volume = std::clamp(effects_volume + delta, 0, MAX_VOLUME);
    apply_volumes();
}

void SoundManager::adjust_music_volume(int delta) {
    music_volume = std::clamp(music_volume + delta, 0, MAX_VOLUME);
    apply_volumes();
}

int SoundManager::get_master_volume() const { return master_volume; }
int SoundManager::get_effects_volume() const { return effects_volume; }
int SoundManager::get_music_volume() const { return music_volume; }
