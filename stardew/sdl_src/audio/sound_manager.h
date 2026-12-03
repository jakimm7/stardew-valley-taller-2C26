#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL2pp/Chunk.hh>
#include <SDL2pp/Mixer.hh>
#include <SDL2pp/Music.hh>
#include <SDL2pp/SDL2pp.hh>

#include "../sdl_constants.h"

class SoundManager {
private:
    std::unordered_map<std::string, std::shared_ptr<SDL2pp::Chunk>> sounds;
    std::unordered_map<std::string, std::shared_ptr<SDL2pp::Music>> music_tracks;
    std::unordered_map<std::string, std::vector<std::string>> zone_music;
    std::unordered_map<std::string, int> playing_channels;
    SDL2pp::Mixer mixer;
    int master_volume = SDL_Constants::DEFAULT_VOLUME;
    int effects_volume = SDL_Constants::DEFAULT_VOLUME;
    int music_volume = SDL_Constants::DEFAULT_VOLUME;

    int effective_effects_volume() const;
    int effective_music_volume() const;
    void apply_volumes();

public:
    SoundManager();
    ~SoundManager() = default;

    void load_sound(const std::string& id, const std::string& path);
    void play_sound(const std::string& id, int loops = 0);
    void stop_sound(const std::string& id);

    void load_music(const std::string& id, const std::string& path);
    void load_music_config(const std::string& path);
    bool play_music(const std::string& id, int loops = 0);
    void stop_music();

    bool is_music_playing() const;
    std::vector<std::string> get_zone_music(const std::string& zone) const;
    void adjust_master_volume(int delta);
    void adjust_effects_volume(int delta);
    void adjust_music_volume(int delta);
    int get_master_volume() const;
    int get_effects_volume() const;
    int get_music_volume() const;
};

#endif
