#ifndef LOBBY_AMBIENCE_H
#define LOBBY_AMBIENCE_H

#include <memory>

#include <SDL2pp/Mixer.hh>
#include <SDL2pp/Music.hh>
#include <SDL2pp/SDL.hh>

// Sonido de pajaros en loop mientras se ve el lobby. Si no hay placa de audio o falta el
// archivo, el lobby sigue andando en silencio.
// Se destruye antes de entrar a la partida: el juego abre su propio audio (SoundManager).
class LobbyAmbience {
public:
    LobbyAmbience();

private:
    std::unique_ptr<SDL2pp::SDL> sdl;
    std::unique_ptr<SDL2pp::Mixer> mixer;
    std::unique_ptr<SDL2pp::Music> birds;
};

#endif
