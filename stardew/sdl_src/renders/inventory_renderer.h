#ifndef INVENTORY_RENDERER_H
#define INVENTORY_RENDERER_H

#include <vector>

#include <SDL2pp/Font.hh>
#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/dtos.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "i_renderer.h"

class InventoryRenderer: public IRenderer {
private:
    int my_id;
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    GameState& game_state;
    mutable SDL2pp::Font quantity_font;

    void render_inventory_bar() const;

    void render_item_quantity(const std::vector<InventorySlotDTO>& slots, size_t i, int slot_x,
                              int slot_y, int slot_width) const;
    void render_inventory_items();
    void render_chest();

public:
    InventoryRenderer(int id, SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                      GameState& game_state);
    ~InventoryRenderer() = default;

    void render() override;
};

#endif
