#include "game.h"

#include <SDL2/SDL.h>  //Sino, no me lee las flags de movimiento
#include <SDL2/SDL_image.h>

#include <SDL2pp/SDL2pp.hh>
#include <fstream>
#include <iostream>
#include <thread>

#include "../../common_src/protocol_constants.h"

Game::Game(int id_jugador, ProtocolSdl& protocol)
    : my_id(id_jugador),
      running(true),
      sdl(SDL_INIT_VIDEO),
      window("Cliente Multijugador - Jugador " + std::to_string(id_jugador),
             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 1200, 720,
             SDL_WINDOW_SHOWN),
      renderer(window, -1,
               SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC),
      texture_manager(renderer),
      protocol(protocol),
      game_state(),
      world_state_receiver(protocol, game_state) {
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
        protocol.send_movement(Protocol_constants::RIGHT);
      } else if (event.key.keysym.sym == SDLK_a ||
                 event.key.keysym.sym == SDLK_LEFT) {
        protocol.send_movement(Protocol_constants::LEFT);
      } else if (event.key.keysym.sym == SDLK_w ||
                 event.key.keysym.sym == SDLK_UP) {
        protocol.send_movement(Protocol_constants::UP);
      } else if (event.key.keysym.sym == SDLK_s ||
                 event.key.keysym.sym == SDLK_DOWN) {
        protocol.send_movement(Protocol_constants::DOWN);
      }
    }
  }
}

void Game::render() {
  renderer.Clear();
  renderer.SetDrawColor(0, 0, 0, 255);

  auto entidades = game_state.get_copy();

  for (const auto& [id, entidad] : entidades) {
    auto textura = texture_manager.get_texture(
        "assets/img/Caverns/Enemies/Orcs/Orc_Walk.png");

    SDL2pp::Rect src_rect(0, 0, 96, 96);
    SDL2pp::Rect dst_rect(entidad.x, entidad.y, 96, 96);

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
  world_state_receiver.start();

  while (running) {
    event_handler();
    render();
  }

  world_state_receiver.stop();
  world_state_receiver.join();
}
