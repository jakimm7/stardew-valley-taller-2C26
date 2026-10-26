#include "game.h"

#include <SDL2/SDL.h>  //Sino, no me lee las flags de movimiento y para cargar imagenes
#include <SDL2/SDL_image.h>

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
      protocol(protocol),
      game_state(),
      sender(protocol, outgoing),
      receiver(protocol, incoming) {
  IMG_Init(IMG_INIT_PNG);
  texture_manager.get_texture("assets/img/Caverns/Enemies/Orcs/Orc_Walk.png");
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

void Game::process_server_messages() {
  ServerResponseDTO response;
  try {
    while (incoming.try_pop(response)) {
      if (response.domain == MAP) {
        game_state.update_world(response.entities);
      } else if (response.domain == MOVEMENT) {
        game_state.update_entity(response.actor_id, response.pos_x,
                                 response.pos_y,
                                 response.action == LEFT ? "left" : "right");
      } else if (response.domain == SETTINGS &&
                 response.action == MULTIPLAYER) {
        std::cout << "Codigo multiplayer: " << response.join_code << std::endl;
        window.SetTitle("Cliente Multijugador - Jugador " +
                        std::to_string(my_id) +
                        " - Codigo: " + response.join_code);
      }
    }
  } catch (const ClosedQueue&) {
    std::cerr << "El servidor cerro la conexion\n";
    running = false;
  }
}

void Game::render() {
  renderer.Clear();
  auto background =
      texture_manager.get_texture("assets/img/Stardew-Valley-1.jpg");
  renderer.Copy(*background, SDL2pp::Rect(0, 0, 1200, 720),
                SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));

  auto entidades = game_state.get_copy();

  for (const auto& [id, entidad] : entidades) {
    auto textura = texture_manager.get_texture(
        "assets/img/Caverns/Enemies/Orcs/Orc_Walk.png");

    SDL2pp::Rect src_rect(SPRITE_SOURCE_X, SPRITE_SOURCE_Y, SPRITE_SOURCE_WIDTH,
                          SPRITE_SOURCE_HEIGHT);
    SDL2pp::Rect dst_rect(entidad.x * TILE_SIZE,
                          entidad.y * TILE_SIZE + SPRITE_DRAW_OFFSET_Y,
                          SPRITE_DRAW_WIDTH, SPRITE_DRAW_HEIGHT);
    if (id != my_id) {
      textura->SetColorMod(255, 100, 100);
    } else {
      textura->SetColorMod(255, 255, 255);
    }

    renderer.Copy(*textura, src_rect, dst_rect);
  }

  renderer.Present();
}

void Game::execute() {
  sender.start();
  receiver.start();

  while (running) {
    event_handler();
    process_server_messages();
    render();
  }

  outgoing.push(OperationDTO{.domain = SESSION_ADMIN, .action = EXIT_CLIENT});
  outgoing.close();
  sender.join();
  protocol.shutdown();
  receiver.join();
}
