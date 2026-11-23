#ifndef BUNDLE_DRAWER_H
#define BUNDLE_DRAWER_H

#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/dtos.h"
#include "../sdl_wrappers/texture_manager.h"

class BundleDrawer {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    SDL2pp::Font name_font;
    SDL2pp::Font text_font;

    std::string capitalized(std::string text);

    void fill(const SDL2pp::Rect& rect, SDL_Color color);
    SDL2pp::Point draw_text(SDL2pp::Font& font, const std::string& text, int x, int y,
                            SDL_Color color);
    SDL2pp::Point draw_wrapped_text(SDL2pp::Font& font, const std::string& text, int x, int y,
                                    int width, SDL_Color color);
    int draw_entry(const BundleEntryDTO& entry, int x, int y, int width);
    SDL2pp::Rect icon_area(const ItemTexture& icon, int x, int y) const;
    void draw_bar(int x, int y, int width, uint16_t donated, uint16_t required);

public:
    BundleDrawer(SDL2pp::Renderer& renderer, TextureManager& texture_manager);
    int draw(const BundleDTO& bundle, int x, int y, int width);
};

#endif
