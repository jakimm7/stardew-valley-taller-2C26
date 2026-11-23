#include "endgame_renderer.h"

#include <algorithm>
#include <string>

#include <SDL2/SDL_ttf.h>

#include "../sdl_constants.h"

namespace {
constexpr char PAPER_PATH[] = "assets/img/map/map_paper.png";
constexpr int PANEL_MARGIN = 40;
constexpr int PANEL_PADDING = 60;
constexpr int LINE_GAP = 6;
constexpr SDL_Color TEXT_COLOR = {74, 29, 13, 255};
constexpr SDL_Color DONE_COLOR = {46, 125, 50, 255};
}  // namespace

EndgameRenderer::EndgameRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                                 GameState& game_state):
        renderer(renderer),
        texture_manager(texture_manager),
        game_state(game_state),
        title_font(SDL_Constants::CHAT_FONT_PATH, 80),
        heading_font(SDL_Constants::CHAT_FONT_PATH, 40),
        text_font(SDL_Constants::CHAT_FONT_PATH, 30) {}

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

void EndgameRenderer::render() {
    if (!game_state.is_endgame_open())
        return;

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, 160);
    renderer.FillRect(
            SDL2pp::Rect(0, 0, SDL_Constants::WINDOW_WIDTH, SDL_Constants::WINDOW_HEIGHT));
    const SDL2pp::Rect panel(PANEL_MARGIN, PANEL_MARGIN,
                             SDL_Constants::WINDOW_WIDTH - 2 * PANEL_MARGIN,
                             SDL_Constants::WINDOW_HEIGHT - 2 * PANEL_MARGIN);
    auto paper = texture_manager.get_texture(PAPER_PATH);
    paper->SetColorMod(255, 255, 255);
    renderer.Copy(*paper, SDL2pp::NullOpt, panel);

    const int x = panel.x + PANEL_PADDING;
    const int width = panel.w - 2 * PANEL_PADDING;
    int y = panel.y + 35;
    y += draw_text(title_font, "Haz completado el juego!", x, y, width, DONE_COLOR, true) + 14;

    const int content_top = y;
    const int content_bottom = panel.y + panel.h - PANEL_PADDING - text_font.GetHeight() - LINE_GAP;
    const int scroll = game_state.get_endgame_scroll();
    renderer.SetClipRect(
            SDL2pp::Rect(x, content_top, width, std::max(0, content_bottom - content_top)));
    y -= scroll;
    const ServerResponseDTO details = game_state.get_endgame();
    const std::string mode = details.multiplayer ? "Multijugador" : "Offline";
    y += draw_text(text_font, "Modo: " + mode + "    |    Dia: " + std::to_string(details.day), x,
                   y, width, TEXT_COLOR, true) +
         LINE_GAP;
    std::string participants = "Participantes: ";
    for (const auto& name: details.participants) {
        if (participants != "Participantes: ")
            participants += ", ";
        participants += name;
    }
    y += draw_text(text_font, participants, x, y, width, TEXT_COLOR, true) + 18;
    y += draw_text(heading_font, "Sets completados", x, y, width, TEXT_COLOR) + LINE_GAP;

    for (const BundleDTO& bundle: details.bundles) {
        if (!bundle.completed)
            continue;
        y += draw_text(heading_font, bundle.name, x, y, width, DONE_COLOR) + LINE_GAP;
        for (const BundleEntryDTO& entry: bundle.entries) {
            std::string label = entry.label;
            if (entry.required > 1)
                label += " " + std::to_string(entry.donated) + "/" + std::to_string(entry.required);
            y += draw_text(text_font, "- " + label, x + 20, y, width - 20, TEXT_COLOR) + LINE_GAP;
        }
        y += 12;
    }
    renderer.SetClipRect();
    game_state.set_endgame_scroll_max(y + scroll - content_bottom);
    draw_text(text_font, "[Arriba/Abajo] Desplazar   [C] o [ESC] Continuar", x,
              panel.y + panel.h - PANEL_PADDING - text_font.GetHeight(), width, TEXT_COLOR, true);
}
