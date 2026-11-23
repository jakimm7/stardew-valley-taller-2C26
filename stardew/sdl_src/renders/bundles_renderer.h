#ifndef BUNDLES_RENDERER_H
#define BUNDLES_RENDERER_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/dtos.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "i_renderer.h"

class BundlesRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    GameState& game_state;
    SDL2pp::Font title_font;
    SDL2pp::Font name_font;
    SDL2pp::Font text_font;

    std::string capitalized(std::string text);

    void fill(const SDL2pp::Rect& rect, SDL_Color color);
    SDL2pp::Point draw_text(SDL2pp::Font& font, const std::string& text, int x, int y,
                            SDL_Color color);
    SDL2pp::Point draw_wrapped_text(SDL2pp::Font& font, const std::string& text, int x, int y,
                                    int width, SDL_Color color);
    int draw_bundle(const BundleDTO& bundle, int x, int y, int width);
    int draw_entry(const BundleEntryDTO& entry, int x, int y, int width);
    SDL2pp::Rect icon_area(const ItemTexture& icon, int x, int y) const;
    void draw_bar(int x, int y, int width, uint16_t donated, uint16_t required);

public:
    BundlesRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                    GameState& game_state);
    void render() override;
};

#endif
