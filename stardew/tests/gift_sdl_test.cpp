#include <atomic>
#include <filesystem>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>
#include <gtest/gtest.h>

#include "../common_src/protocol_constants.h"
#include "../sdl_src/renders/dialogue_renderer.h"
#include "../sdl_src/sdl_wrappers/input_handler.h"
#include "../sdl_src/sdl_wrappers/output_handler.h"

using namespace Protocol_constants;

namespace {
class WorkingDirectory {
private:
    std::filesystem::path previous = std::filesystem::current_path();

public:
    WorkingDirectory() { std::filesystem::current_path(SDL_TEST_PROJECT_DIR); }
    ~WorkingDirectory() { std::filesystem::current_path(previous); }
};
}  // namespace

TEST(GiftSDLTest, OfertaRespuestaYRechazo) {
    WorkingDirectory assets_directory;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL2pp::SDL sdl(SDL_INIT_VIDEO);
    SDL2pp::SDLTTF ttf;
    SDL2pp::Window window("Regalos", 0, 0, 1200, 720, SDL_WINDOW_HIDDEN);
    SDL2pp::Renderer renderer(window, -1, SDL_RENDERER_SOFTWARE);
    TextureManager textures(renderer);
    GameState state;
    WorldMap world;
    world.add_zone(Zone("farm", ZoneKind::Farm, 40, 30, 1));
    std::atomic<bool> running{true};
    bool menu_open = false;
    bool chest_open = false;
    bool return_to_lobby = false;
    Queue<OperationDTO> outgoing;
    Queue<ServerResponseDTO> incoming;
    InputHandler input(1, outgoing, running, state, world, menu_open, chest_open, return_to_lobby);
    OutputHandler output(1, window, running, incoming, state);
    DialogueRenderer dialogue(renderer, state, textures, menu_open);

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
    key.key.keysym.sym = SDLK_y;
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
}
