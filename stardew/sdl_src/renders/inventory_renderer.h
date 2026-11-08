#ifndef INVENTORY_RENDERER_H
#define INVENTORY_RENDERER_H

#include <vector>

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

    void render_inventory_bar() const;
    void render_inventory_items();

public:
    InventoryRenderer(int id, SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                      GameState& game_state);
    ~InventoryRenderer() = default;

    void render() override;
};

#endif
