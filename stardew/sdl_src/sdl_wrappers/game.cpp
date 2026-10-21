#include "game.h"

#include <SDL2/SDL.h>

#include <SDL2pp/SDL2pp.hh>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

// =================================================================
// MOCK DE RED (A BORRAR CUANDO TUS COMPAÑEROS TE DEN LOS SOCKETS)
// =================================================================
const std::string ARCHIVO_SERVER = "partida.txt";

void inicializar_server_falso() {
  std::ifstream in(ARCHIVO_SERVER);
  if (!in.is_open()) {
    std::ofstream out(ARCHIVO_SERVER);
    out << "100 150\n400 150\n";  // X e Y iniciales de Jugador 1 y Jugador 2
  }
}

void enviar_movimiento_mock(int mi_id, int delta_x) {
  // 1. Lee las posiciones actuales
  std::ifstream in(ARCHIVO_SERVER);
  int x1 = 100, y1 = 150, x2 = 400, y2 = 150;
  if (in >> x1 >> y1 >> x2 >> y2) {
    in.close();

    // 2. Aplica tu movimiento
    if (mi_id == 1) x1 += delta_x;
    if (mi_id == 2) x2 += delta_x;

    // 3. Sobreescribe el "servidor"
    std::ofstream out(ARCHIVO_SERVER);
    out << x1 << " " << y1 << "\n" << x2 << " " << y2 << "\n";
  }
}

void hilo_receptor_mock(GameState& state, bool& running) {
  while (running) {
    std::ifstream in(ARCHIVO_SERVER);
    int x1, y1, x2, y2;

    // Si logra leer el archivo, actualiza la memoria compartida
    if (in >> x1 >> y1 >> x2 >> y2) {
      state.update_entity(1, x1, y1, "walk");
      state.update_entity(2, x2, y2, "walk");
    }
    in.close();

    // Duerme 33ms (simula recibir datos a ~30 FPS)
    std::this_thread::sleep_for(std::chrono::milliseconds(33));
  }
}

Game::Game(int id_jugador)
    : my_id(id_jugador),
      running(true),
      sdl(SDL_INIT_VIDEO),
      window("Cliente Multijugador - Jugador " + std::to_string(id_jugador),
             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 800, 600,
             SDL_WINDOW_SHOWN),
      renderer(window, -1,
               SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC),
      texture_manager(renderer),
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
      if (event.key.keysym.sym == SDLK_d ||
          event.key.keysym.sym == SDLK_RIGHT) {
        enviar_movimiento_mock(my_id, 5);
      } else if (event.key.keysym.sym == SDLK_a ||
                 event.key.keysym.sym == SDLK_LEFT) {
        enviar_movimiento_mock(my_id, -5);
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

void Game::execute() {
  inicializar_server_falso();

  // Lanzamos el hilo receptor
  std::thread red_thread(hilo_receptor_mock, std::ref(game_state),
                         std::ref(running));

  // El Game Loop principal queda hiper legible
  while (running) {
    event_handler();
    render();
  }

  red_thread.join();
}
