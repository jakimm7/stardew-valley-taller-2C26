#include "game.h"

#include <SDL2/SDL.h>  //Sino, no me lee las flags de movimiento
#include <SDL2/SDL_image.h>

#include <SDL2pp/SDL2pp.hh>
#include <fstream>
#include <iostream>
#include <thread>

#include "../../common_src/protocol_constants.h"

namespace {
constexpr int TILE_SIZE = 32;
}

Game::Game(int id_jugador, ClientProtocol& protocol)
    : my_id(id_jugador),
      running(true),
      sdl(SDL_INIT_VIDEO),
      window("Cliente Multijugador - Jugador " + std::to_string(id_jugador),
             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 1200, 720,
             SDL_WINDOW_SHOWN),
      renderer(window, -1, SDL_RENDERER_PRESENTVSYNC),
      texture_manager(renderer),
      protocol(protocol),
      game_state(),
      sender(protocol, outgoing),
      receiver(protocol, incoming) {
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
        outgoing.push(OperationDTO{.domain = Protocol_constants::MOVEMENT, .action = Protocol_constants::RIGHT});
      } else if (event.key.keysym.sym == SDLK_a ||
                 event.key.keysym.sym == SDLK_LEFT) {
        outgoing.push(OperationDTO{.domain = Protocol_constants::MOVEMENT, .action = Protocol_constants::LEFT});
      } else if (event.key.keysym.sym == SDLK_w ||
                 event.key.keysym.sym == SDLK_UP) {
        outgoing.push(OperationDTO{.domain = Protocol_constants::MOVEMENT, .action = Protocol_constants::UP});
      } else if (event.key.keysym.sym == SDLK_s ||
                 event.key.keysym.sym == SDLK_DOWN) {
        outgoing.push(OperationDTO{.domain = Protocol_constants::MOVEMENT, .action = Protocol_constants::DOWN});
      } else if (event.key.keysym.sym == SDLK_m) {
        outgoing.push(OperationDTO{.domain = Protocol_constants::SETTINGS, .action = Protocol_constants::MULTIPLAYER});
      }
    }
  }
}

void Game::process_server_messages() {
  ServerResponseDTO response;
  try {
    while (incoming.try_pop(response)) {
      if (response.domain == Protocol_constants::MAP) {
        game_state.update_world(response.entities);
      } else if (response.domain == Protocol_constants::MOVEMENT) {
        game_state.update_entity(response.actor_id, response.pos_x, response.pos_y,
                                 response.action == Protocol_constants::LEFT ? "left" : "right");
      } else if (response.domain == Protocol_constants::SETTINGS &&
                 response.action == Protocol_constants::MULTIPLAYER) {
        std::cout << "Codigo multiplayer: " << response.join_code << std::endl;
        window.SetTitle("Cliente Multijugador - Jugador " + std::to_string(my_id) +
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
  renderer.SetDrawColor(0, 0, 0, 255);

  auto entidades = game_state.get_copy();

  for (const auto& [id, entidad] : entidades) {
    auto textura = texture_manager.get_texture(
        "assets/img/Caverns/Enemies/Orcs/Orc_Walk.png");

    SDL2pp::Rect src_rect(0, 0, 96, 96);
    SDL2pp::Rect dst_rect(entidad.x * TILE_SIZE, entidad.y * TILE_SIZE, 96, 96);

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

  outgoing.push(OperationDTO{.domain = Protocol_constants::SESSION_ADMIN,
                             .action = Protocol_constants::EXIT_CLIENT});
  outgoing.close();
  sender.join();
  protocol.shutdown();
  receiver.join();
}
