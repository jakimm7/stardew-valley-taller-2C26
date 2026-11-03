#include "inventory_render.h"

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"  // Acá tendrás que definir las posiciones (X, Y)

using namespace Protocol_constants;
using namespace SDL_Constants;

namespace {
constexpr size_t INVENTORY_SLOT_COUNT = 9;
constexpr int INVENTORY_SLOT_SIZE = 40;
constexpr int INVENTORY_ITEM_SIZE = 25;
constexpr int INVENTORY_PADDING_X = 21;
constexpr int INVENTORY_PADDING_Y = 13;
}  // namespace

InventoryRender::InventoryRender(int id, SDL2pp::Renderer& renderer,
                                 TextureManager& texture_manager, GameState& game_state):
        my_id(id), renderer(renderer), texture_manager(texture_manager), game_state(game_state) {}

void InventoryRender::render_inventory_bar() const {
    auto inventory_bar = texture_manager.get_texture(INVENTORY_BAR);
    SDL2pp::Rect dst_rect(POS_X_INVENTORY_BAR, POS_Y_INVENTORY_BAR, INVENTORY_BAR_WIDTH,
                          INVENTORY_BAR_HEIGHT);
    renderer.Copy(*inventory_bar, SDL2pp::NullOpt, dst_rect);
}

void InventoryRender::render_inventory_items() {
    std::vector<InventorySlotDTO> slots = game_state.get_player_inventory(my_id);

    for (size_t i = 0; i < slots.size() && i < INVENTORY_SLOT_COUNT; ++i) {
        if (slots[i].item_id == ITEM_NONE)
            continue;

        int item_x = POS_X_INVENTORY_BAR + INVENTORY_PADDING_X +
                     (static_cast<int>(i) * INVENTORY_SLOT_SIZE);
        int item_y = POS_Y_INVENTORY_BAR + INVENTORY_PADDING_Y;
        auto item_texture = texture_manager.get_texture("assets/img/Tools/item_" +
                                                        std::to_string(slots[i].item_id) + ".png");
        renderer.Copy(*item_texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(item_x, item_y, INVENTORY_ITEM_SIZE, INVENTORY_ITEM_SIZE));
    }
}

void InventoryRender::render() {
    render_inventory_bar();
    render_inventory_items();
}
