#ifndef ENDGAME_RENDERER_H
#define ENDGAME_RENDERER_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "bundle_drawer.h"
#include "i_renderer.h"

class EndgameRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    GameState& game_state;
    SDL2pp::Font title_font;
    SDL2pp::Font heading_font;
    SDL2pp::Font text_font;
    BundleDrawer bundle_drawer;

    void render_background(const SDL2pp::Rect& panel);
    int draw_text(SDL2pp::Font& font, const std::string& text, int x, int y, int width,
                  SDL_Color color, bool centered = false);
    void draw_details(int x, int& y, int width, const ServerResponseDTO details,
                      const std::string mode);
    void draw_bundles(int x, int& y, int width, const ServerResponseDTO details);
    void draw_footer(int x, int& y, int width, int scroll, int content_bottom,
                     const SDL2pp::Rect& panel);

public:
    EndgameRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                    GameState& game_state);
    void render() override;
};

#endif
