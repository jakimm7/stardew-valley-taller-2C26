#ifndef GAME_H_
#define GAME_H_

#include <SDL2pp/SDL2pp.hh>

#include "../../client_src/protocol_sdl.h"
#include "game_state.h"
#include "texture_manager.h"

class Game {
 private:
  int my_id;
  bool running;

  SDL2pp::SDL sdl;
  SDL2pp::Window window;
  SDL2pp::Renderer renderer;

  TextureManager texture_manager;
  ProtocolSdl& protocol;
  GameState game_state;

  void event_handler();
  void render();
  void thread_receptor_red(ProtocolSdl& protocol, GameState& state,
                           bool& running);

 public:
  explicit Game(int id_jugador, ProtocolSdl& protocol);
  ~Game() = default;

  // Arranca el juego
  void execute();
};

#endif
