#include "bundles_renderer.h"

#include <string>

#include "../sdl_constants.h"

using namespace SDL_Constants;

BundlesRenderer::BundlesRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                                 GameState& game_state):
        renderer(renderer),
        texture_manager(texture_manager),
        game_state(game_state),
        title_font(SDL_Constants::CHAT_FONT_PATH, TITLE_FONT_SIZE),
        text_font(SDL_Constants::CHAT_FONT_PATH, TEXT_FONT_SIZE),
        bundle_drawer(renderer, texture_manager) {}

void BundlesRenderer::render() {
    if (!game_state.is_bundles_panel_open())
        return;

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    fill(SDL2pp::Rect(0, 0, SDL_Constants::WINDOW_WIDTH, SDL_Constants::WINDOW_HEIGHT),
         SHADE_COLOR);
    const SDL2pp::Rect panel(PANEL_MARGIN_BUNDLES, PANEL_MARGIN_BUNDLES,
                             SDL_Constants::WINDOW_WIDTH - 2 * PANEL_MARGIN_BUNDLES,
                             SDL_Constants::WINDOW_HEIGHT - 2 * PANEL_MARGIN_BUNDLES);
    auto paper = texture_manager.get_texture(PAPER_PATH);
    paper->SetColorMod(255, 255, 255);
    renderer.Copy(*paper, SDL2pp::NullOpt, panel);

    const int x = panel.x + PANEL_PADDING_BUNDLES;
    const int width = panel.w - 2 * PANEL_PADDING_BUNDLES;
    int y = panel.y + PANEL_PADDING_BUNDLES;
    y += draw_text(title_font, TITLE, x, y, TEXT_COLOR_BUNDLES).y + TITLE_GAP;
    for (const BundleDTO& bundle: game_state.get_bundles())
        y += bundle_drawer.draw(bundle, x, y, width) - BUNDLE_GAP;

    draw_text(text_font, FOOTER, x,
              panel.y + panel.h - PANEL_PADDING_BUNDLES - text_font.GetHeight(),
              TEXT_COLOR_BUNDLES);
}

void BundlesRenderer::fill(const SDL2pp::Rect& rect, SDL_Color color) {
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(rect);
}

SDL2pp::Point BundlesRenderer::draw_text(SDL2pp::Font& font, const std::string& text, int x, int y,
                                         SDL_Color color) {
    if (text.empty())
        return SDL2pp::Point(0, font.GetHeight());
    SDL2pp::Texture texture(renderer, font.RenderUTF8_Blended(text, color));
    const SDL2pp::Point size(texture.GetWidth(), texture.GetHeight());
    renderer.Copy(texture, SDL2pp::NullOpt, SDL2pp::Rect(x, y, size.x, size.y));
    return size;
}
