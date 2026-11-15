#include "game.h"

#include <fstream>
#include <iostream>

#include <SDL2/SDL_image.h>  // Si no lo pongo no me corre las flags
#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

Game::Game(int id_jugador, ClientProtocol& protocol):
        my_id(id_jugador),
        running(true),
        sdl(SDL_INIT_VIDEO),
        ttf(),
        window("Cliente Multijugador - Jugador " + std::to_string(id_jugador),
               SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, WINDOW_WIDTH, WINDOW_HEIGHT,
               SDL_WINDOW_SHOWN),
        renderer(window, -1, SDL_RENDERER_PRESENTVSYNC),
        texture_manager(renderer),
        game_state(),
        camera_renderer(renderer, texture_manager, game_state, id_jugador),
        inventory_renderer(my_id, renderer, texture_manager, game_state),
        shop_renderer(renderer, game_state),
        ui_renderer(my_id, renderer, texture_manager, game_state, menu_open),
        protocol(protocol),
        sender(protocol, outgoing),
        receiver(protocol, incoming),
        input_handler(my_id, outgoing, running, game_state, menu_open, return_to_lobby),
        output_handler(id_jugador, window, running, incoming, game_state),
        sound_manager(),
        sound_player(sound_manager, game_state) {

    renderers.push_back(&camera_renderer);
    renderers.push_back(&ui_renderer);
    renderers.push_back(&inventory_renderer);
    renderers.push_back(&shop_renderer);

    sound_manager.load_sound("player_damage", "assets/sfx/ow.wav");
    sound_manager.load_sound("enemy_damage", "assets/sfx/hitEnemy.wav");
    sound_manager.load_sound("money", "assets/sfx/coins.wav");
    sound_manager.load_sound("water", "assets/sfx/wateringCan.wav");
    sound_manager.load_sound("menu", "assets/music/menu.wav");

    SDL_Surface* cursor_surface = IMG_Load(NORMAL_CURSOR_PATH);
    if (cursor_surface != nullptr) {
        my_cursor = SDL_CreateColorCursor(cursor_surface, 0, 0);
        if (my_cursor != nullptr) {
            SDL_SetCursor(my_cursor);
        }
        SDL_FreeSurface(cursor_surface);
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
    for (IRenderer* r: renderers) {
        r->render();
    }
    renderer.Present();
}

bool Game::execute() {
    sender.start();
    receiver.start();

    while (running) {
        input_handler.poll_events();
        output_handler.process_messages();
        render_game();
        sound_player.update();
    }

    close_everything();
    return return_to_lobby;
}

Game::~Game() {
    if (my_cursor != nullptr) {
        SDL_FreeCursor(my_cursor);
    }
}
