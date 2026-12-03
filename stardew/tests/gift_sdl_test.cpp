#include <atomic>
#include <filesystem>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>
#include <gtest/gtest.h>

#include "../common_src/protocol_constants.h"
#include "../sdl_src/audio/sound_player.h"
#include "../sdl_src/handlers/input_handler.h"
#include "../sdl_src/handlers/output_handler.h"
#include "../sdl_src/renders/bundles_renderer.h"
#include "../sdl_src/renders/camera_renderer.h"
#include "../sdl_src/renders/dialogue_renderer.h"
#include "../sdl_src/renders/endgame_renderer.h"
#include "../sdl_src/renders/ui_renderer.h"
#include "../sdl_src/sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

namespace {
class WorkingDirectory {
private:
    std::filesystem::path previous = std::filesystem::current_path();

public:
    WorkingDirectory() { std::filesystem::current_path(SDL_TEST_PROJECT_DIR); }
    ~WorkingDirectory() { std::filesystem::current_path(previous); }
};
}  // namespace

TEST(GiftSDLTest, RelojToleraDiaCero) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window("Reloj", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    TextureManager textures(renderer);
    GameState state;
    state.update_time(0, 6, 0);
    UIRenderer ui(1, renderer, textures, state);
    EXPECT_NO_THROW(ui.render());
}

TEST(GiftSDLTest, FiltroDeCamaraRespetaHoraYVentanaRedimensionada) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window("Dia y noche", 0, 0, 1000, 800, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    renderer.SetLogicalSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    TextureManager textures(renderer);
    GameState state;
    WorldMap world;
    CameraRenderer camera(renderer, textures, state, 1, world);

    auto sample = [&](uint8_t hour, uint8_t minute, int x, int y) {
        state.update_time(1, hour, minute);
        renderer.SetDrawColor(255, 255, 255, 255);
        renderer.Clear();
        camera.render();
        const SDL_Rect pixel_area{x, y, 1, 1};
        Uint32 pixel = 0;
        EXPECT_EQ(SDL_RenderReadPixels(renderer.Get(), &pixel_area, SDL_PIXELFORMAT_ARGB8888,
                                       &pixel, sizeof(pixel)),
                  0);
        return pixel;
    };

    const Uint32 day = sample(7, 0, 500, 400);
    EXPECT_EQ(day, sample(18, 0, 500, 400));
    const Uint32 sunset = sample(19, 0, 500, 400);
    const Uint32 night = sample(20, 0, 500, 400);
    EXPECT_NE(day, sunset);
    EXPECT_NE(sunset, night);
    EXPECT_EQ(night, sample(0, 0, 500, 400));
    EXPECT_EQ(night, sample((DAY_START_MINUTE - 1) / 60, (DAY_START_MINUTE - 1) % 60, 500, 400));
    EXPECT_EQ(night, sample(23, 59, 10, 110));
}

TEST(GiftSDLTest, ChatConservaSoloLosUltimosSieteMensajes) {
    GameState state;
    for (int index = 0; index < 10; ++index)
        state.add_chat_message("Jugador", std::to_string(index), index % 2 == 0);

    const auto messages = state.get_chat_messages();
    ASSERT_EQ(messages.size(), 7u);
    for (size_t index = 0; index < messages.size(); ++index) {
        EXPECT_EQ(messages[index].text, std::to_string(index + 3));
        EXPECT_EQ(messages[index].sender, "Jugador");
        EXPECT_EQ(messages[index].is_private, (index + 3) % 2 == 0);
    }
}

TEST(GiftSDLTest, ChatPropioUsaElIdLocalYLaEntidadConservaElNombre) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::Window window("POV", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    std::atomic<bool> running{true};
    Queue<ServerResponseDTO> incoming;
    GameState state;
    OutputHandler output(7, window, running, incoming, state);

    EntityDTO player{};
    player.entity_id = 7;
    player.type = ENTITY_TYPE_PLAYER;
    player.name = "Luna";
    state.update_world({player});
    ASSERT_EQ(state.get_entities().at(7).name, "Luna");

    ServerResponseDTO own{};
    own.domain = CHAT;
    own.action = PLAYER_CHAT;
    own.status = STATUS_OK;
    own.actor_id = 7;
    own.message = "Mensaje mio";
    incoming.push(own);
    own.actor_id = 9;
    own.message = "Mensaje ajeno";
    incoming.push(own);
    output.process_messages();

    const auto messages = state.get_chat_messages();
    ASSERT_EQ(messages.size(), 2u);
    EXPECT_TRUE(messages[0].is_own);
    EXPECT_FALSE(messages[1].is_own);
}

TEST(GiftSDLTest, BorradorDelChatQuedaFijoAbajoDelHistorial) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window("Chat", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    TextureManager textures(renderer);
    GameState state;
    UIRenderer ui(1, renderer, textures, state);
    state.set_chat_draft("Escribiendo");
    SDL2pp::Font font(CHAT_FONT_PATH, CHAT_FONT_SIZE);
    const SDL_Rect area{POS_X_CHAT + CHAT_PANEL_PADDING,
                        POS_Y_CHAT + CHAT_PANEL_MAX_HEIGHT - CHAT_PANEL_PADDING - font.GetHeight(),
                        CHAT_TEXT_WIDTH, font.GetHeight()};
    std::vector<Uint32> before(static_cast<size_t>(area.w * area.h));
    std::vector<Uint32> after(before.size());

    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();
    ui.render();
    ASSERT_EQ(SDL_RenderReadPixels(renderer.Get(), &area, SDL_PIXELFORMAT_ARGB8888, before.data(),
                                   area.w * static_cast<int>(sizeof(Uint32))),
              0);
    state.add_chat_message("Jugador", std::string(200, 'a'), false);
    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();
    ui.render();
    ASSERT_EQ(SDL_RenderReadPixels(renderer.Get(), &area, SDL_PIXELFORMAT_ARGB8888, after.data(),
                                   area.w * static_cast<int>(sizeof(Uint32))),
              0);
    EXPECT_EQ(before, after);
}

TEST(GiftSDLTest, PrecargaTexturasYCargaFotogramasDeLanzallamas) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::Window window("Texturas", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    TextureManager textures(renderer);
    for (const char* prefix: {PATH_FLAMETHROWER_VERTICAL, PATH_FLAMETHROWER_HORIZONTAL}) {
        for (int frame: {1, 2, FLAMETHROWER_IDLE_FRAME})
            EXPECT_NO_THROW(
                    textures.get_texture(std::string(prefix) + std::to_string(frame) + ".png"));
    }
    EXPECT_THROW(textures.get_texture("assets/img/no_existe.png"), std::runtime_error);
}

TEST(GiftSDLTest, CatalogoSeMuestraDebajoDelDialogoYSeCierraConEl) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window("Catalogo", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    VideoSettings video_settings(window);
    SoundManager sound_manager;
    TextureManager textures(renderer);
    GameState state;
    WorldMap world;
    std::atomic<bool> running{true};
    bool menu_open = false;
    bool settings_open = false;
    bool chest_open = false;
    bool return_to_lobby = false;
    Queue<OperationDTO> outgoing;
    Queue<ServerResponseDTO> incoming;
    InputHandler input(1, outgoing, running, state, world, sound_manager, video_settings, menu_open,
                       settings_open, chest_open, return_to_lobby);
    OutputHandler output(1, window, running, incoming, state);
    DialogueRenderer dialogue(renderer, state, textures, sound_manager, video_settings, menu_open,
                              settings_open);
    state.open_merchant(2, "Pierre", "Hola", {"/consultar_catalogo", "/comprar <item> <cantidad>"});

    SDL_Event click{};
    click.type = SDL_MOUSEBUTTONDOWN;
    click.button.button = SDL_BUTTON_LEFT;
    click.button.x = MERCHANT_DIALOG_COMMAND_X + 10;
    click.button.y = MERCHANT_DIALOG_COMMAND_Y + 10;
    ASSERT_EQ(SDL_PushEvent(&click), 1);
    input.poll_events();
    OperationDTO request{};
    ASSERT_TRUE(outgoing.try_pop(request));
    EXPECT_EQ(request.action, MERCHANT_CHAT);
    EXPECT_EQ(request.target_id, 2);
    EXPECT_EQ(request.message, "consultar_catalogo");

    ServerResponseDTO response{};
    response.domain = CHAT;
    response.action = MERCHANT_CHAT;
    response.status = STATUS_OK;
    response.sub_action = MERCHANT_REPLY_CATALOG;
    response.target_id = 2;
    for (int index = 0; index < 100; ++index) response.message += "Papa a 10, ";
    incoming.push(response);
    output.process_messages();
    ASSERT_TRUE(state.get_merchant_dialog());
    ASSERT_TRUE(state.get_merchant_dialog()->catalog);
    EXPECT_EQ(*state.get_merchant_dialog()->catalog, response.message);
    EXPECT_TRUE(state.get_chat_messages().empty());
    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();
    EXPECT_NO_THROW(dialogue.render());
    const SDL_Rect merchant_border{MERCHANT_DIALOG_X, MERCHANT_DIALOG_Y, 1, 1};
    const SDL_Rect catalog_border{MERCHANT_DIALOG_X, MERCHANT_CATALOG_Y, 1, 1};
    Uint32 merchant_pixel = 0;
    Uint32 catalog_pixel = 0;
    ASSERT_EQ(SDL_RenderReadPixels(renderer.Get(), &merchant_border, SDL_PIXELFORMAT_ARGB8888,
                                   &merchant_pixel, sizeof(merchant_pixel)),
              0);
    ASSERT_EQ(SDL_RenderReadPixels(renderer.Get(), &catalog_border, SDL_PIXELFORMAT_ARGB8888,
                                   &catalog_pixel, sizeof(catalog_pixel)),
              0);
    EXPECT_EQ(merchant_pixel, catalog_pixel);
    EXPECT_GT(state.get_merchant_dialog()->catalog_scroll_max, 0);

    SDL_Event wheel{};
    wheel.type = SDL_MOUSEWHEEL;
    wheel.wheel.y = -1;
    ASSERT_EQ(SDL_PushEvent(&wheel), 1);
    input.poll_events();
    EXPECT_GT(state.get_merchant_dialog()->catalog_scroll, 0);

    response.sub_action = 0;
    response.message = "Compra completada";
    incoming.push(response);
    output.process_messages();
    ASSERT_EQ(state.get_chat_messages().size(), 1u);
    EXPECT_EQ(state.get_chat_messages()[0].text, "Compra completada");
    response.sub_action = MERCHANT_REPLY_CATALOG;
    response.target_id = 3;
    response.message = "Catalogo de otro comerciante";
    incoming.push(response);
    output.process_messages();
    EXPECT_NE(*state.get_merchant_dialog()->catalog, response.message);
    response.target_id = 2;
    response.status = STATUS_ERROR;
    response.message = "Tenes que acercarte al comerciante";
    incoming.push(response);
    output.process_messages();
    ASSERT_EQ(state.get_chat_messages().size(), 2u);
    EXPECT_EQ(state.get_chat_messages()[1].text, response.message);
    SDL_Event key{};
    key.type = SDL_KEYDOWN;
    key.key.keysym.sym = SDLK_ESCAPE;
    ASSERT_EQ(SDL_PushEvent(&key), 1);
    input.poll_events();
    EXPECT_FALSE(state.get_merchant_dialog());

    response.status = STATUS_OK;
    response.sub_action = MERCHANT_REPLY_CATALOG;
    incoming.push(response);
    output.process_messages();
    EXPECT_FALSE(state.get_merchant_dialog());
    EXPECT_EQ(state.get_chat_messages().size(), 2u);
}

TEST(GiftSDLTest, FinalAbreResumenYEscLoCierraInclusoConMapaAbierto) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window("Final", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    VideoSettings video_settings(window);
    SoundManager sound_manager;
    TextureManager textures(renderer);
    GameState state;
    WorldMap world;
    std::atomic<bool> running{true};
    bool menu_open = false;
    bool settings_open = false;
    bool chest_open = false;
    bool return_to_lobby = false;
    Queue<OperationDTO> outgoing;
    Queue<ServerResponseDTO> incoming;
    InputHandler input(1, outgoing, running, state, world, sound_manager, video_settings, menu_open,
                       settings_open, chest_open, return_to_lobby);
    OutputHandler output(1, window, running, incoming, state);
    BundlesRenderer bundles_renderer(renderer, textures, state);
    EndgameRenderer endgame_renderer(renderer, textures, state);
    SoundPlayer sound_player(sound_manager, state, world);
    state.toggle_world_map();

    ServerResponseDTO completed{};
    completed.domain = SERVER_IMPULSE;
    completed.action = CENTER_COMPLETED;
    completed.multiplayer = true;
    completed.day = 17;
    completed.participants = {"Ana", "Luis"};
    BundleDTO bundle{};
    bundle.name = "Cultivos";
    bundle.completed = true;
    for (int index = 0; index < 4; ++index) {
        BundleEntryDTO entry{};
        entry.label = "Un requisito muy largo que debe ocupar varias lineas";
        entry.donated = 1;
        entry.required = 1;
        bundle.entries.push_back(entry);
    }
    for (int index = 0; index < 8; ++index) completed.bundles.push_back(bundle);
    incoming.push(completed);
    output.process_messages();
    ASSERT_TRUE(state.is_endgame_open());
    EXPECT_FALSE(state.is_bundles_panel_open());
    EXPECT_EQ(state.get_endgame().participants, completed.participants);
    ASSERT_EQ(state.get_endgame().bundles.size(), 8u);
    EXPECT_TRUE(state.get_endgame().bundles[0].completed);
    state.set_bundles({});
    EXPECT_EQ(state.get_endgame().bundles.size(), 8u);
    EXPECT_NO_THROW(endgame_renderer.render());
    sound_player.update();
    EXPECT_TRUE(sound_manager.is_music_playing());

    SDL_Event wheel{};
    wheel.type = SDL_MOUSEWHEEL;
    wheel.wheel.y = -1;
    ASSERT_EQ(SDL_PushEvent(&wheel), 1);
    input.poll_events();
    EXPECT_GT(state.get_endgame_scroll(), 0);
    EXPECT_NO_THROW(endgame_renderer.render());

    SDL_Event key{};
    key.type = SDL_KEYDOWN;
    key.key.keysym.sym = SDLK_ESCAPE;
    ASSERT_EQ(SDL_PushEvent(&key), 1);
    input.poll_events();
    EXPECT_FALSE(state.is_endgame_open());
    EXPECT_FALSE(state.is_bundles_panel_open());
    EXPECT_TRUE(state.is_world_map_open());
    state.open_bundles_panel();
    EXPECT_NO_THROW(bundles_renderer.render());
    EXPECT_FALSE(state.is_endgame_open());
    sound_player.update();
    EXPECT_FALSE(sound_manager.is_music_playing());
}

TEST(GiftSDLTest, OfertaRespuestaYRechazo) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window("Regalos", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    VideoSettings video_settings(window);
    SoundManager sound_manager;
    TextureManager textures(renderer);
    GameState state;
    WorldMap world;
    world.add_zone(Zone("farm", ZoneKind::Farm, 40, 30, 1));
    std::atomic<bool> running{true};
    bool menu_open = false;
    bool sound_settings_open = false;
    bool chest_open = false;
    bool return_to_lobby = false;
    Queue<OperationDTO> outgoing;
    Queue<ServerResponseDTO> incoming;
    InputHandler input(1, outgoing, running, state, world, sound_manager, video_settings, menu_open,
                       sound_settings_open, chest_open, return_to_lobby);
    OutputHandler output(1, window, running, incoming, state);
    DialogueRenderer dialogue(renderer, state, textures, sound_manager, video_settings, menu_open,
                              sound_settings_open);

    ServerResponseDTO offered{};
    offered.domain = SERVER_IMPULSE;
    offered.action = GIFT_OFFERED;
    offered.actor_id = 7;
    offered.sender_name = "Ana";
    offered.message = "Ana te quiere regalar 3 frutilla (perfecta)";
    offered.items = {{.item_id = ITEM_STRAWBERRY, .quality = QUALITY_PERFECT, .quantity = 3}};
    incoming.push(offered);
    output.process_messages();
    ASSERT_TRUE(state.get_gift_offer());
    EXPECT_EQ(state.get_gift_offer()->message, offered.message);
    EXPECT_EQ(state.get_gift_offer()->item.quality, QUALITY_PERFECT);
    EXPECT_NO_THROW(dialogue.render());

    SDL_Event key{};
    key.type = SDL_KEYDOWN;
    key.key.keysym.sym = SDLK_s;
    ASSERT_EQ(SDL_PushEvent(&key), 1);
    input.poll_events();
    OperationDTO operation{};
    ASSERT_TRUE(outgoing.try_pop(operation));
    EXPECT_EQ(operation.sub_action, GIFT_ACCEPT);
    EXPECT_EQ(operation.target_id, 7);
    EXPECT_TRUE(state.get_gift_offer());

    ServerResponseDTO failed{};
    failed.domain = INTERACT;
    failed.action = PLAYER;
    failed.status = STATUS_ERROR;
    failed.sub_action = GIFT_ACCEPT;
    failed.message = "No tenes lugar en el inventario para el regalo";
    incoming.push(failed);
    output.process_messages();
    ASSERT_TRUE(state.get_gift_offer());
    EXPECT_EQ(state.get_gift_offer()->error_message, failed.message);
    EXPECT_NO_THROW(dialogue.render());

    key.key.keysym.sym = SDLK_n;
    ASSERT_EQ(SDL_PushEvent(&key), 1);
    input.poll_events();
    ASSERT_TRUE(outgoing.try_pop(operation));
    EXPECT_EQ(operation.sub_action, GIFT_REJECT);
    EXPECT_EQ(operation.target_id, 7);

    ServerResponseDTO rejected{};
    rejected.domain = INTERACT;
    rejected.action = PLAYER;
    rejected.status = STATUS_OK;
    rejected.sub_action = GIFT_REJECT;
    incoming.push(rejected);
    output.process_messages();
    EXPECT_FALSE(state.get_gift_offer());

    incoming.push(offered);
    output.process_messages();
    ServerResponseDTO expired{};
    expired.domain = SERVER_IMPULSE;
    expired.action = GIFT_RESULT;
    expired.sub_action = GIFT_EXPIRED;
    incoming.push(expired);
    output.process_messages();
    EXPECT_FALSE(state.get_gift_offer());

    incoming.push(offered);
    output.process_messages();
    ServerResponseDTO accepted{};
    accepted.domain = INTERACT;
    accepted.action = PLAYER;
    accepted.status = STATUS_OK;
    accepted.sub_action = GIFT_ACCEPT;
    incoming.push(accepted);
    output.process_messages();
    EXPECT_FALSE(state.get_gift_offer());

    EntityDTO local{};
    local.entity_id = 1;
    local.type = ENTITY_TYPE_PLAYER;
    local.pos_x = 100;
    local.pos_y = 100;
    EntityDTO other = local;
    other.entity_id = 7;
    other.pos_x = 200;
    state.update_world({local, other});
    state.set_selected_inventory_slot(4);
    SDL_Event click{};
    click.type = SDL_MOUSEBUTTONDOWN;
    click.button.button = SDL_BUTTON_LEFT;
    click.button.x = static_cast<int>(210 * SDL_Constants::CAMERA_ZOOM);
    click.button.y = static_cast<int>(110 * SDL_Constants::CAMERA_ZOOM);
    ASSERT_EQ(SDL_PushEvent(&click), 1);
    input.poll_events();
    ASSERT_TRUE(outgoing.try_pop(operation));
    EXPECT_EQ(operation.action, PLAYER);
    EXPECT_EQ(operation.sub_action, GIFT_OFFER);
    EXPECT_EQ(operation.target_id, 7);
    EXPECT_EQ(operation.sub_target_id, 4);

    menu_open = true;
    SDL_Event menu_click{};
    menu_click.type = SDL_MOUSEBUTTONDOWN;
    menu_click.button.button = SDL_BUTTON_LEFT;
    menu_click.button.x = MENU_OPTION_X + MENU_OPTION_WIDTH / 2;
    menu_click.button.y = MENU_OPTION_Y + (MENU_OPTION_HEIGHT + MENU_OPTION_GAP) + 10;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    ASSERT_TRUE(sound_settings_open);
    EXPECT_NO_THROW(dialogue.render());

    menu_click.button.x = SOUND_MINUS_X + SOUND_BUTTON_WIDTH / 2;
    menu_click.button.y = SOUND_ROW_Y + SOUND_BUTTON_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_EQ(window.GetWidth(), 960);
    EXPECT_EQ(window.GetHeight(), 576);

    menu_click.button.x = SOUND_PLUS_X + SOUND_BUTTON_WIDTH / 2;
    menu_click.button.y = SOUND_ROW_Y + SOUND_ROW_GAP + SOUND_BUTTON_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    ASSERT_TRUE(video_settings.fullscreen());

    menu_click.button.x = SOUND_PLUS_X + SOUND_BUTTON_WIDTH / 2;
    menu_click.button.y = SOUND_ROW_Y + SOUND_BUTTON_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_EQ(video_settings.windowed_size().x, 1200);
    EXPECT_EQ(video_settings.windowed_size().y, 720);

    menu_click.button.x = SOUND_MINUS_X + SOUND_BUTTON_WIDTH / 2;
    menu_click.button.y = SOUND_ROW_Y + SOUND_ROW_GAP + SOUND_BUTTON_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_FALSE(video_settings.fullscreen());
    EXPECT_EQ(window.GetWidth(), 1200);
    EXPECT_EQ(window.GetHeight(), 720);

    menu_click.button.x = SOUND_MINUS_X + SOUND_BUTTON_WIDTH / 2;
    menu_click.button.y = SOUND_ROW_Y + 2 * SOUND_ROW_GAP + SOUND_BUTTON_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_EQ(sound_manager.get_master_volume(), DEFAULT_VOLUME - VOLUME_STEP);

    menu_click.button.y = SOUND_ROW_Y + 3 * SOUND_ROW_GAP + SOUND_BUTTON_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_EQ(sound_manager.get_effects_volume(), DEFAULT_VOLUME - VOLUME_STEP);

    menu_click.button.y = SOUND_ROW_Y + 4 * SOUND_ROW_GAP + SOUND_BUTTON_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_EQ(sound_manager.get_music_volume(), DEFAULT_VOLUME - VOLUME_STEP);

    menu_click.button.x = SOUND_PLUS_X + SOUND_BUTTON_WIDTH / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_EQ(sound_manager.get_music_volume(), DEFAULT_VOLUME);

    menu_click.button.x = MENU_OPTION_X + MENU_OPTION_WIDTH / 2;
    menu_click.button.y = SOUND_BACK_Y + MENU_OPTION_HEIGHT / 2;
    ASSERT_EQ(SDL_PushEvent(&menu_click), 1);
    input.poll_events();
    EXPECT_FALSE(sound_settings_open);
}

TEST(GiftSDLTest, ConfiguracionConVentanaRedimensionada) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::Window window("Video", 0, 0, 1000, 800, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    renderer.SetLogicalSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    VideoSettings video_settings(window);
    SoundManager sound_manager;
    GameState state;
    WorldMap world;
    std::atomic<bool> running{true};
    bool menu_open = true;
    bool sound_settings_open = true;
    bool chest_open = false;
    bool return_to_lobby = false;
    Queue<OperationDTO> outgoing;
    InputHandler input(1, outgoing, running, state, world, sound_manager, video_settings, menu_open,
                       sound_settings_open, chest_open, return_to_lobby);

    SDL_Event click{};
    click.type = SDL_MOUSEBUTTONDOWN;
    click.button.windowID = SDL_GetWindowID(window.Get());
    click.button.button = SDL_BUTTON_LEFT;
    SDL_RenderLogicalToWindow(renderer.Get(), SOUND_MINUS_X + SOUND_BUTTON_WIDTH / 2,
                              SOUND_ROW_Y + 2 * SOUND_ROW_GAP + SOUND_BUTTON_HEIGHT / 2,
                              &click.button.x, &click.button.y);
    ASSERT_EQ(SDL_PushEvent(&click), 1);
    input.poll_events();
    EXPECT_EQ(sound_manager.get_master_volume(), DEFAULT_VOLUME - VOLUME_STEP);

    float logical_x = 0;
    float logical_y = 0;
    SDL_RenderWindowToLogical(renderer.Get(), 500, 400, &logical_x, &logical_y);
    EXPECT_NEAR(logical_x, WINDOW_WIDTH / 2.0f, 1.0f);
    EXPECT_NEAR(logical_y, WINDOW_HEIGHT / 2.0f, 1.0f);
}
