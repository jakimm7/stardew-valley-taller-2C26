#ifndef SHOP_RENDERER_H
#define SHOP_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "../sdl_wrappers/game_state.h"

#include "i_renderer.h"

class ShopRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    GameState& game_state;
    mutable SDL2pp::Font clock_font;

    void render_background_chat() const;
    void render_npc_name_and_greeting(auto merchant) const;
    void render_escape_text() const;
    void render_merchant_commands(std::optional<MerchantDialog> merchant) const;
    void render_merchant_dialog() const;

public:
    ShopRenderer(SDL2pp::Renderer& renderer, GameState& game_state);

    void render() override;
};

#endif
