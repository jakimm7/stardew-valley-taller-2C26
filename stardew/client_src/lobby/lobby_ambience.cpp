#include "lobby_ambience.h"

#include <iostream>

#include <SDL2/SDL.h>
#include <SDL2pp/Exception.hh>

namespace {
constexpr char BIRDS_PATH[] = "assets/sfx/pajaros.mp3";
constexpr int BIRDS_VOLUME = 30;  // de 0 a 128 (MIX_MAX_VOLUME): bajito, de fondo
constexpr int FADE_IN_MS = 1500;
constexpr int MIXER_CHUNK_SIZE = 4096;
constexpr int LOOP_FOREVER = -1;
}  // namespace

LobbyAmbience::LobbyAmbience() {
    try {
        sdl = std::make_unique<SDL2pp::SDL>(SDL_INIT_AUDIO);
        mixer = std::make_unique<SDL2pp::Mixer>(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT,
                                                MIX_DEFAULT_CHANNELS, MIXER_CHUNK_SIZE);
        birds = std::make_unique<SDL2pp::Music>(BIRDS_PATH);
        mixer->SetMusicVolume(BIRDS_VOLUME);
        mixer->FadeInMusic(*birds, LOOP_FOREVER, FADE_IN_MS);
    } catch (const SDL2pp::Exception& error) {
        std::cerr << "Lobby sin sonido ambiente: " << error.what() << '\n';
    }
}
