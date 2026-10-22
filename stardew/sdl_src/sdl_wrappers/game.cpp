#include "game.h"

#include <SDL2/SDL.h>

#include <SDL2pp/SDL2pp.hh>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

Game::Game(int id_jugador, ProtocolSdl& protocol)
    : my_id(id_jugador),
      running(true),
      sdl(SDL_INIT_VIDEO),
      window("Cliente Multijugador - Jugador " + std::to_string(id_jugador),
             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 800, 600,
             SDL_WINDOW_SHOWN),
      renderer(window, -1,
               SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC),
      texture_manager(renderer),
      protocol(protocol),
      game_state() {
  // Precargamos la textura al nacer la app
  texture_manager.get_texture("assets/img/Caverns/Enemies/Orcs/Orc_Walk.png");
}

void Game::event_handler() {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      running = false;

    } else if (event.type == SDL_KEYDOWN) {
      // IMPORTANTE: Cambiá "RIGHT" y "LEFT" por las constantes exactas
      // que tus compañeros definieron en protocol_constants.h

      if (event.key.keysym.sym == SDLK_d ||
          event.key.keysym.sym == SDLK_RIGHT) {
        protocol.send_movement(Protocol_constants::RIGHT);

      } else if (event.key.keysym.sym == SDLK_a ||
                 event.key.keysym.sym == SDLK_LEFT) {
        protocol.send_movement(Protocol_constants::LEFT);
      }
    }
  }
}

void Game::render() {
  renderer.SetDrawColor(0, 0, 0, 255);
  renderer.Clear();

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

void Game::thread_receptor_red(ProtocolSdl& protocol, GameState& state,
                               bool& running) {
  while (running) {
    // Escucha al servidor constantemente
    auto estado_opt = protocol.receive_world_state();

    if (estado_opt.has_value()) {
      // Obtenemos la lista de entidades actualizada
      std::vector<EntityDTO> entidades = estado_opt.value();

      // Acá tenés que actualizar tu GameState
      // Por ejemplo, iterando y actualizando o pisando el estado anterior.
      // state.actualizar_mundo(entidades);

    } else {
      // Si devuelve nullopt, significa que el servidor se desconectó
      running = false;
    }
  }
}

void Game::execute() {
  // Lanzamos el hilo pasándole el protocolo real
  std::thread red_thread(&Game::thread_receptor_red, this, std::ref(protocol),
                         std::ref(game_state), std::ref(running));

  while (running) {
    event_handler();
    render();
  }

  red_thread.join();
}
