#include "game.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

#include <SDL2/SDL_image.h>  // Si no lo pongo no me corre las flags
#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

Game::Game(int id_jugador, ClientProtocol& protocol, const WorldMap& world_map):
        my_id(id_jugador),
        running(true),
        sdl(SDL_INIT_VIDEO),
        ttf(),
        window("Cliente Multijugador - Jugador " + std::to_string(id_jugador),
               SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, WINDOW_WIDTH, WINDOW_HEIGHT,
               SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE),
        renderer(window, -1, SDL_RENDERER_PRESENTVSYNC),
        video_settings(window),
        sound_manager(),
        texture_manager(renderer),
        game_state(),
        camera_renderer(renderer, texture_manager, game_state, id_jugador, world_map),
        inventory_renderer(my_id, renderer, texture_manager, game_state),
        dialogue_renderer(renderer, game_state, texture_manager, sound_manager, video_settings,
                          menu_open, sound_settings_open),
        ui_renderer(my_id, renderer, texture_manager, game_state),
        map_render(renderer, texture_manager, game_state, world_map, id_jugador),
        bundles_renderer(renderer, texture_manager, game_state),
        endgame_renderer(renderer, texture_manager, game_state),
        protocol(protocol),
        sender(protocol, outgoing),
        receiver(protocol, incoming),
        input_handler(my_id, outgoing, running, game_state, world_map, sound_manager,
                      video_settings, menu_open, sound_settings_open, chest_open, return_to_lobby),
        output_handler(id_jugador, window, running, incoming, game_state),
        sound_player(sound_manager, game_state, world_map) {

    renderer.SetLogicalSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    renderers.push_back(&camera_renderer);
    renderers.push_back(&ui_renderer);
    renderers.push_back(&inventory_renderer);
    renderers.push_back(&dialogue_renderer);
    renderers.push_back(&map_render);
    renderers.push_back(&bundles_renderer);
    renderers.push_back(&endgame_renderer);
}

void Game::close_everything() {
    if (return_to_lobby)
        outgoing.push(OperationDTO{.domain = SETTINGS, .action = Protocol_constants::EXIT_GAME});
    else
        outgoing.push(OperationDTO{.domain = SESSION_ADMIN, .action = EXIT_CLIENT});
    outgoing.close();
    sender.join();
    if (!return_to_lobby)
        protocol.shutdown();
    receiver.join();
}

void Game::render_game() {
    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();
    for (IRenderer* r: renderers) {
        r->render();
    }
    renderer.Present();
}

void Game::cfr(const steady_clock::duration rate, steady_clock::time_point& actual_time) {
    auto elapsed = steady_clock::now() - actual_time;
    auto rest = rate - elapsed;

    if (rest < steady_clock::duration::zero()) {
        auto behind = -rest;
        rest = rate - (behind % rate);
        actual_time += behind + rest;
    }

    std::this_thread::sleep_for(rest);
    actual_time += rate;
}

bool Game::execute() {
    sender.start();
    receiver.start();

    const auto rate =
            duration_cast<steady_clock::duration>(duration<double>(1.0 / FRAMES_PER_SECOND));
    auto actual_time = steady_clock::now();

    while (running) {
        input_handler.poll_events();
        cursor.show_hand(input_handler.is_pointing_at_clickable());
        output_handler.process_messages();
        render_game();
        sound_player.update();
        cfr(rate, actual_time);
    }

    close_everything();
    return return_to_lobby;
}
