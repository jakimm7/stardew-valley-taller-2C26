#include "game.h"

#include <SDL2/SDL_image.h>  // Si no lo pongo no me corre las flags

#include <SDL2pp/SDL2pp.hh>
#include <fstream>
#include <iostream>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

Game::Game(int id_jugador, ClientProtocol& protocol)
    : my_id(id_jugador),
      running(true),
      sdl(SDL_INIT_VIDEO),
      window("Cliente Multijugador - Jugador " + std::to_string(id_jugador),
             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, WINDOW_WIDTH,
             WINDOW_HEIGHT, SDL_WINDOW_SHOWN),
      renderer(window, -1, SDL_RENDERER_PRESENTVSYNC),
      texture_manager(renderer),
      game_state(),
      camera_renderer(renderer, texture_manager, game_state, id_jugador),
      ui_renderer(my_id, renderer, texture_manager, game_state),
      protocol(protocol),
      sender(protocol, outgoing),
      receiver(protocol, incoming),
      input_handler(outgoing, running),
      server_handler(id_jugador, window, running, incoming, game_state) {
  renderers.push_back(&camera_renderer);
  renderers.push_back(&ui_renderer);
}

void Game::event_handler() { input_handler.poll_events(); }

void Game::process_server_messages() { server_handler.process_messages(); }

void Game::close_everything() {
  outgoing.push(OperationDTO{.domain = SESSION_ADMIN, .action = EXIT_CLIENT});
  outgoing.close();
  sender.join();
  protocol.shutdown();
  receiver.join();
}

void Game::render_game() {
  renderer.Clear();
  for (IRenderer* r : renderers) {
    r->render();
  }
  renderer.Present();
}

void Game::execute() {
  sender.start();
  receiver.start();

  while (running) {
    event_handler();
    process_server_messages();
    render_game();
  }

  close_everything();
}
