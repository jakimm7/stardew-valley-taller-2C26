#include "inventory_renderer.h"

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"  // Acá tendrás que definir las posiciones (X, Y)

using namespace Protocol_constants;
using namespace SDL_Constants;

InventoryRenderer::InventoryRenderer(int id, SDL2pp::Renderer& renderer,
                                     TextureManager& texture_manager, GameState& game_state):
        my_id(id), renderer(renderer), texture_manager(texture_manager), game_state(game_state) {}

void InventoryRenderer::render_inventory_bar() const {
    auto inventory_bar = texture_manager.get_texture(INVENTORY_BAR);
    SDL2pp::Rect dst_rect(POS_X_INVENTORY_BAR, POS_Y_INVENTORY_BAR, INVENTORY_BAR_WIDTH,
                          INVENTORY_BAR_HEIGHT);
    renderer.Copy(*inventory_bar, SDL2pp::NullOpt, dst_rect);

    const size_t selected_slot = game_state.get_selected_inventory_slot();
    if (selected_slot >= INVENTORY_SLOT_COUNT) {
        return;
    }

    renderer.SetDrawColor(220, 45, 45, 255);
    const int slot_x = POS_X_INVENTORY_BAR + INVENTORY_PADDING_X - 15 +
                       static_cast<int>(selected_slot) * (INVENTORY_SLOT_SIZE + 3);

    renderer.FillRect(SDL2pp::Rect(slot_x, SLOT_Y, SLOT_SIZE, BORDER_WIDTH));
    renderer.FillRect(
            SDL2pp::Rect(slot_x, SLOT_Y + SLOT_SIZE - BORDER_WIDTH, SLOT_SIZE, BORDER_WIDTH));
    renderer.FillRect(SDL2pp::Rect(slot_x, SLOT_Y, BORDER_WIDTH, SLOT_SIZE));
    renderer.FillRect(
            SDL2pp::Rect(slot_x + SLOT_SIZE - BORDER_WIDTH, SLOT_Y, BORDER_WIDTH, SLOT_SIZE));
}

void InventoryRenderer::render_inventory_items() {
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

void InventoryRenderer::render() {
    render_inventory_bar();
    render_inventory_items();
}
