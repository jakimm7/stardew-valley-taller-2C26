#include "sound_manager.h"

#include <iostream>

SoundManager::SoundManager():
        mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 4096) {
    load_sound("player_damage", "assets/sfx/ow.wav");
    load_sound("enemy_damage", "assets/sfx/hitEnemy.wav");
    load_sound("money", "assets/sfx/coins.wav");
    load_sound("water", "assets/sfx/wateringCan.wav");
    load_sound("menu", "assets/music/menu.wav");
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

void SoundManager::play_sound(const std::string& id) {
    auto it = sounds.find(id);
    if (it != sounds.end()) {
        stop_sound(id);
        playing_channels[id] = mixer.PlayChannel(-1, *it->second);
    }
}

void SoundManager::stop_sound(const std::string& id) {
    auto channel = playing_channels.find(id);
    if (channel == playing_channels.end())
        return;

    mixer.HaltChannel(channel->second);
    playing_channels.erase(channel);
}
