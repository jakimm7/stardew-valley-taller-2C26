#include "sound_manager.h"

SoundManager::SoundManager():
        mixer(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 4096) {}

void SoundManager::load_sound(const std::string& id, const std::string& path) {
    if (sounds.find(id) != sounds.end()) {
        return;
    }
    // Creamos el chunk usando directamente SDL2pp
    auto sound_chunk = std::make_shared<SDL2pp::Chunk>(path);
    sounds[id] = sound_chunk;
}

void SoundManager::play_sound(const std::string& id) {
    auto it = sounds.find(id);
    if (it != sounds.end()) {
        // ¡Usamos la interfaz orientada a objetos de la librería!
        // Desreferenciamos el shared_ptr con '*' porque mixer.PlayChannel espera un Chunk&
        mixer.PlayChannel(-1, *it->second);
    }
}
