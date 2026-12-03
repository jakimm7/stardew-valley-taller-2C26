#ifndef BUNDLES_RENDERER_H
#define BUNDLES_RENDERER_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "bundle_drawer.h"
#include "i_renderer.h"

class BundlesRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    GameState& game_state;
    SDL2pp::Font title_font;
    SDL2pp::Font text_font;
    BundleDrawer bundle_drawer;

    void fill(const SDL2pp::Rect& rect, SDL_Color color);
    SDL2pp::Point draw_text(SDL2pp::Font& font, const std::string& text, int x, int y,
                            SDL_Color color);

public:
    BundlesRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                    GameState& game_state);
    void render() override;
};

#endif
