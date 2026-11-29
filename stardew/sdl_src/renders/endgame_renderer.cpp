#include "endgame_renderer.h"

#include <algorithm>
#include <string>

#include <SDL2/SDL_ttf.h>

#include "../sdl_constants.h"

using namespace SDL_Constants;

EndgameRenderer::EndgameRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                                 GameState& game_state):
        renderer(renderer),
        texture_manager(texture_manager),
        game_state(game_state),
        title_font(CHAT_FONT_PATH, 80),
        heading_font(CHAT_FONT_PATH, 40),
        text_font(CHAT_FONT_PATH, 30),
        bundle_drawer(renderer, texture_manager) {}

void EndgameRenderer::render_background(const SDL2pp::Rect& panel) {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, 160);
    renderer.FillRect(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    auto paper = texture_manager.get_texture(PAPER_PATH);
    paper->SetColorMod(255, 255, 255);
    renderer.Copy(*paper, SDL2pp::NullOpt, panel);
}

int EndgameRenderer::draw_text(SDL2pp::Font& font, const std::string& text, int x, int y, int width,
                               SDL_Color color, bool centered) {
    if (text.empty())
        return font.GetHeight();
    SDL2pp::Surface surface(TTF_RenderUTF8_Blended_Wrapped(font.Get(), text.c_str(), color,
                                                           static_cast<Uint32>(width)));
    SDL2pp::Texture texture(renderer, surface);
    const int left = centered ? x + (width - texture.GetWidth()) / 2 : x;
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(left, y, texture.GetWidth(), texture.GetHeight()));
    return texture.GetHeight();
}

void EndgameRenderer::draw_details(int x, int& y, int width, const ServerResponseDTO details,
                                   const std::string mode) {
    y += draw_text(text_font, "Modo: " + mode + "    |    Dia: " + std::to_string(details.day), x,
                   y, width, TEXT_COLOR_ENDGAME, true) +
         LINE_GAP_ENDGAME;
    std::string participants = "Participantes: ";
    for (const auto& name: details.participants) {
        if (participants != "Participantes: ")
            participants += ", ";
        participants += name;
    }
    y += draw_text(text_font, participants, x, y, width, TEXT_COLOR_ENDGAME, true) + 18;
}

void EndgameRenderer::draw_bundles(int x, int& y, int width, const ServerResponseDTO details) {
    y += draw_text(heading_font, "Sets completados", x, y, width, TEXT_COLOR_ENDGAME) +
         LINE_GAP_ENDGAME;

    for (const BundleDTO& bundle: details.bundles) {
        if (!bundle.completed)
            continue;
        y += bundle_drawer.draw(bundle, x, y, width) - BUNDLE_GAP;
    }
}

void EndgameRenderer::draw_footer(int x, int& y, int width, int scroll, int content_bottom,
                                  const SDL2pp::Rect& panel) {
    renderer.SetClipRect();
    game_state.set_endgame_scroll_max(y + scroll - content_bottom);
    draw_text(text_font, "[Arriba/Abajo] Desplazar   [C] o [ESC] Continuar", x,
              panel.y + panel.h - PANEL_PADDING_ENDGAME - text_font.GetHeight(), width,
              TEXT_COLOR_ENDGAME, true);
}

void EndgameRenderer::render() {
    if (!game_state.is_endgame_open())
        return;
    const SDL2pp::Rect panel(PANEL_MARGIN_ENDGAME, PANEL_MARGIN_ENDGAME,
                             WINDOW_WIDTH - 2 * PANEL_MARGIN_ENDGAME,
                             WINDOW_HEIGHT - 2 * PANEL_MARGIN_ENDGAME);
    render_background(panel);

    const int x = panel.x + PANEL_PADDING_ENDGAME;
    const int width = panel.w - 2 * PANEL_PADDING_ENDGAME;
    int y = panel.y + 35;
    y += draw_text(title_font, "Has completado el juego!", x, y, width, DONE_COLOR, true) + 14;

    const int content_top = y;
    const int content_bottom =
            panel.y + panel.h - PANEL_PADDING_ENDGAME - text_font.GetHeight() - LINE_GAP_ENDGAME;
    const int scroll = game_state.get_endgame_scroll();
    renderer.SetClipRect(
            SDL2pp::Rect(x, content_top, width, std::max(0, content_bottom - content_top)));
    y -= scroll;
    const ServerResponseDTO details = game_state.get_endgame();
    const std::string mode = details.multiplayer ? "Multijugador" : "Offline";

    draw_details(x, y, width, details, mode);
    draw_bundles(x, y, width, details);
    draw_footer(x, y, width, scroll, content_bottom, panel);
}
