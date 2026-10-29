#include "game.h"

#include <SDL2/SDL_image.h>  // Sin este include no me lee las flags

#include <SDL2pp/SDL2pp.hh>
#include <fstream>
#include <iostream>
#include <thread>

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
      receiver(protocol, incoming) {
  renderers.push_back(&camera_renderer);
  renderers.push_back(&ui_renderer);
}

void Game::event_handler() {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      running = false;

    } else if (event.type == SDL_KEYDOWN) {
      if (event.key.keysym.sym == SDLK_d ||
          event.key.keysym.sym == SDLK_RIGHT) {
        outgoing.push(OperationDTO{.domain = MOVEMENT, .action = RIGHT});
      } else if (event.key.keysym.sym == SDLK_a ||
                 event.key.keysym.sym == SDLK_LEFT) {
        outgoing.push(OperationDTO{.domain = MOVEMENT, .action = LEFT});
      } else if (event.key.keysym.sym == SDLK_w ||
                 event.key.keysym.sym == SDLK_UP) {
        outgoing.push(OperationDTO{.domain = MOVEMENT, .action = UP});
      } else if (event.key.keysym.sym == SDLK_s ||
                 event.key.keysym.sym == SDLK_DOWN) {
        outgoing.push(OperationDTO{.domain = MOVEMENT, .action = DOWN});
      } else if (event.key.keysym.sym == SDLK_m) {
        outgoing.push(OperationDTO{.domain = SETTINGS, .action = MULTIPLAYER});
      }
    }
  }
}
//                                                 ---------------
//                                                 ordenar estos if's
//                                                 xq me duele la cabeza
//                                                 ---------------
void Game::process_server_messages() {
  ServerResponseDTO response;
  try {
    while (incoming.try_pop(response)) {
      if (response.domain == MAP) {
        game_state.update_world(response.entities);
      } else if (response.domain == MOVEMENT) {
        game_state.update_entity(response.actor_id, response.pos_x,
                                 response.pos_y, response.action);
      } else if (response.domain == SETTINGS &&
                 response.action == MULTIPLAYER) {
        std::cout << "Codigo multiplayer: " << response.join_code << std::endl;
        window.SetTitle("Cliente Multijugador - Jugador " +
                        std::to_string(my_id) +
                        " - Codigo: " + response.join_code);
      } /*else if (response.domain == HEALTH) {
        // tiene que tener alguna data de la cantidad de vida que se saco
        game_state.update_entity_health(response.actor_id, response.hp);
      } else if (response.domain == ENERGY) {
        // tiene que tener alguna data de la cantidad de energia que se saco
        game_state.update_entity_energy(response.actor_id, response.energy);
      }*/
    }
  } catch (const ClosedQueue&) {
    std::cerr << "El servidor cerro la conexion\n";
    running = false;
  }
}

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
