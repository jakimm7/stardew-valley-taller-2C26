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
      protocol(protocol),
      game_state(),
      sender(protocol, outgoing),
      receiver(protocol, incoming) {}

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
                                 response.pos_y, response.action);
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

int Game::render_direction(std::string direction) const {
  if (direction == "right") {
    return RIGHT_MOVEMENT;
  } else if (direction == "up") {
    return UP_MOVEMENT;
  } else if (direction == "left") {
    return LEFT_MOVEMENT;
  }
  return DOWN_MOVEMENT;
}

void Game::set_color_by_id(int id, SDL2pp::Texture& texture) const {
  if (id != my_id) {
    texture.SetColorMod(255, 100, 100);
  } else {
    texture.SetColorMod(255, 255, 255);
  }
}

void Game::render_background(SDL2pp::Renderer& renderer,
                             TextureManager& texture_manager,
                             const SDL2pp::Rect& camera) const {
  auto background = texture_manager.get_texture(BACKGROUND_PATH);

  renderer.Copy(*background, camera,
                SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
}

void Game::render_pj(EntityRender entidad, int id, SDL2pp::Texture& textura,
                     const SDL2pp::Rect& camera) {
  int direction_row = render_direction(entidad.state);

  SDL2pp::Rect src_rect(SPRITE_SOURCE_X, direction_row * SPRITE_FRAME_HEIGHT,
                        SPRITE_SOURCE_WIDTH, SPRITE_SOURCE_HEIGHT);

  SDL2pp::Rect dst_rect(
      (entidad.x * TILE_SIZE) - camera.x,
      ((entidad.y * TILE_SIZE) + SPRITE_DRAW_OFFSET_Y) - camera.y,
      SPRITE_DRAW_WIDTH, SPRITE_DRAW_HEIGHT);

  set_color_by_id(id, textura);
  renderer.Copy(textura, src_rect, dst_rect);
}

void Game::render_ui_bar(SDL2pp::Renderer& renderer,
                         TextureManager& texture_manager) const {
  auto health_bar = texture_manager.get_texture(BARS);

  int pos_x = WINDOW_WIDTH - BAR_WIDTH - BAR_PADDING;
  int pos_y = WINDOW_HEIGHT - BAR_HEIGHT - BAR_PADDING;

  SDL2pp::Rect dst_rect(pos_x, pos_y, BAR_WIDTH, BAR_HEIGHT);

  renderer.Copy(*health_bar, SDL2pp::NullOpt, dst_rect);
}

void Game::render_ui_clock(SDL2pp::Renderer& renderer,
                           TextureManager& texture_manager) const {
  auto clock = texture_manager.get_texture(CLOCK);

  int pos_x = WINDOW_WIDTH - CLOCK_WIDTH - CLOCK_PADDING;
  int pos_y = CLOCK_PADDING;

  SDL2pp::Rect dst_rect(pos_x, pos_y, CLOCK_WIDTH, CLOCK_HEIGHT);

  renderer.Copy(*clock, SDL2pp::NullOpt, dst_rect);
}

void Game::render() {
  renderer.Clear();

  auto entidades = game_state.get_copy();

  SDL2pp::Rect camera(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

  auto it = entidades.find(my_id);
  if (it != entidades.end()) {
    const EntityRender& mi_pj = it->second;

    int pixel_x = mi_pj.x * TILE_SIZE;
    int pixel_y = mi_pj.y * TILE_SIZE;

    camera.x = pixel_x + (SPRITE_DRAW_WIDTH / 2) - (WINDOW_WIDTH / 2);
    camera.y = pixel_y + (SPRITE_DRAW_HEIGHT / 2) - (WINDOW_HEIGHT / 2);

    if (camera.x < 0) camera.x = 0;
    if (camera.y < 0) camera.y = 0;
    if (camera.x > MAP_WIDTH - camera.w) camera.x = MAP_WIDTH - camera.w;
    if (camera.y > MAP_HEIGHT - camera.h) camera.y = MAP_HEIGHT - camera.h;
  }

  render_background(renderer, texture_manager, camera);

  for (const auto& [id, entidad] : entidades) {
    auto textura = texture_manager.get_texture(CLINT_PATH);
    render_pj(entidad, id, *textura, camera);
  }

  render_ui_bar(renderer, texture_manager);
  render_ui_clock(renderer, texture_manager);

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
