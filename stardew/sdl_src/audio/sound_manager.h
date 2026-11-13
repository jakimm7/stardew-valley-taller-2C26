#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include <memory>
#include <string>
#include <unordered_map>

#include <SDL2pp/Chunk.hh>
#include <SDL2pp/Mixer.hh>
#include <SDL2pp/SDL2pp.hh>

class SoundManager {
private:
    std::unordered_map<std::string, std::shared_ptr<SDL2pp::Chunk>> sounds;
    std::unordered_map<std::string, int> playing_channels;
    SDL2pp::Mixer mixer;

public:
    SoundManager();
    ~SoundManager() = default;

    void load_sound(const std::string& id, const std::string& path);
    void play_sound(const std::string& id);
    void stop_sound(const std::string& id);
};

#endif
