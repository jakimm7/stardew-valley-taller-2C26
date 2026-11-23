#ifndef LOBBY_AMBIENCE_H
#define LOBBY_AMBIENCE_H

#include <memory>

#include <SDL2pp/Mixer.hh>
#include <SDL2pp/Music.hh>
#include <SDL2pp/SDL.hh>

class LobbyAmbience {
public:
    LobbyAmbience();

private:
    std::unique_ptr<SDL2pp::SDL> sdl;
    std::unique_ptr<SDL2pp::Mixer> mixer;
    std::unique_ptr<SDL2pp::Music> birds;
};

#endif
