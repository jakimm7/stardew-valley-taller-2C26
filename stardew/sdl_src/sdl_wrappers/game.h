#ifndef GAME_H_
#define GAME_H_

#include <atomic>

#include <SDL2pp/SDL2pp.hh>

#include "../../client_src/network/client_protocol.h"
#include "../../client_src/network/client_receiver.h"
#include "../../client_src/network/client_sender.h"
#include "../../common_src/dtos.h"
#include "../../common_src/queue.h"
#include "../audio/sound_manager.h"
#include "../audio/sound_player.h"
#include "../handlers/input_handler.h"
#include "../handlers/output_handler.h"
#include "../renders/bundles_renderer.h"
#include "../renders/camera_renderer.h"
#include "../renders/dialogue_renderer.h"
#include "../renders/endgame_renderer.h"
#include "../renders/inventory_renderer.h"
#include "../renders/map_render.h"
#include "../renders/ui_renderer.h"

#include "game_cursor.h"
#include "game_state.h"
#include "texture_manager.h"
#include "video_settings.h"

using namespace std::chrono;

class Game {
private:
    int my_id;
    std::atomic<bool> running;

    SDL2pp::SDL sdl;
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    VideoSettings video_settings;

    SoundManager sound_manager;
    bool menu_open = false;
    bool sound_settings_open = false;
    bool chest_open = false;
    bool return_to_lobby = false;

    TextureManager texture_manager;
    GameState game_state;
    CameraRenderer camera_renderer;
    InventoryRenderer inventory_renderer;
    DialogueRenderer dialogue_renderer;
    std::vector<IRenderer*> renderers;

    UIRenderer ui_renderer;
    MapRender map_render;
    BundlesRenderer bundles_renderer;
    EndgameRenderer endgame_renderer;
    ClientProtocol& protocol;
    Queue<OperationDTO> outgoing;
    Queue<ServerResponseDTO> incoming;
    ClientSender sender;
    ClientReceiver receiver;
    InputHandler input_handler;
    OutputHandler output_handler;
    GameCursor cursor;

    SoundPlayer sound_player;

    void render_game();
    void close_everything();
    void cfr(const steady_clock::duration rate, steady_clock::time_point& actual_time);

public:
    explicit Game(int id_jugador, ClientProtocol& protocol, const WorldMap& world_map);

    bool execute();
};

#endif
