#include "bundles_renderer.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include <SDL2/SDL_ttf.h>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

namespace {
constexpr char PAPER_PATH[] = "assets/img/map/map_paper.png";
constexpr int PANEL_MARGIN = 40;
constexpr int PANEL_PADDING = 56;
constexpr int TITLE_FONT_SIZE = 28;
constexpr int NAME_FONT_SIZE = 20;
constexpr int TEXT_FONT_SIZE = 15;
constexpr int TITLE_GAP = 14;
constexpr int BUNDLE_GAP = 10;
constexpr int LINE_GAP = 4;
constexpr int STATUS_GAP = 12;
constexpr int ICON_SIZE = 32;
constexpr int ICON_MAX_UPSCALE = 2;
constexpr int ICON_GAP = 8;
constexpr int ENTRY_COLUMNS = 4;
constexpr int BAR_HEIGHT = 6;
constexpr int BAR_GAP = 4;
constexpr uint16_t SINGLE_STEP = 1;

constexpr SDL_Color SHADE_COLOR = {0, 0, 0, 160};
constexpr SDL_Color TEXT_COLOR = {74, 29, 13, 255};
constexpr SDL_Color DONE_COLOR = {46, 125, 50, 255};
constexpr SDL_Color NOTE_COLOR = {180, 90, 20, 255};
constexpr SDL_Color BAR_BACKGROUND_COLOR = {120, 90, 60, 255};
constexpr SDL_Color BAR_FILL_COLOR = {90, 170, 70, 255};

const std::string TITLE = "Progreso";
const std::string COMPLETED_TEXT = "Completo";
const std::string REWARD_PREFIX = "Premio: ";
const std::string COUNT_SEPARATOR = "/";
const std::string FOOTER =
        "[F] Donar ítem seleccionado   [G] Donar oro   [I] Empezar pelea   [R] Reclamar   "
        "[C] Cerrar";

std::string capitalized(std::string text) {
    if (!text.empty())
        text.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(text.front())));
    return text;
}
}  // namespace

BundlesRenderer::BundlesRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                                 GameState& game_state):
        renderer(renderer),
        texture_manager(texture_manager),
        game_state(game_state),
        title_font(SDL_Constants::CHAT_FONT_PATH, TITLE_FONT_SIZE),
        name_font(SDL_Constants::CHAT_FONT_PATH, NAME_FONT_SIZE),
        text_font(SDL_Constants::CHAT_FONT_PATH, TEXT_FONT_SIZE) {}

void BundlesRenderer::render() {
    if (!game_state.is_bundles_panel_open())
        return;

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    fill(SDL2pp::Rect(0, 0, SDL_Constants::WINDOW_WIDTH, SDL_Constants::WINDOW_HEIGHT),
         SHADE_COLOR);
    const SDL2pp::Rect panel(PANEL_MARGIN, PANEL_MARGIN,
                             SDL_Constants::WINDOW_WIDTH - 2 * PANEL_MARGIN,
                             SDL_Constants::WINDOW_HEIGHT - 2 * PANEL_MARGIN);
    auto paper = texture_manager.get_texture(PAPER_PATH);
    paper->SetColorMod(255, 255, 255);
    renderer.Copy(*paper, SDL2pp::NullOpt, panel);

    const int x = panel.x + PANEL_PADDING;
    const int width = panel.w - 2 * PANEL_PADDING;
    int y = panel.y + PANEL_PADDING;
    y += draw_text(title_font, TITLE, x, y, TEXT_COLOR).y + TITLE_GAP;
    for (const BundleDTO& bundle: game_state.get_bundles())
        y += draw_bundle(bundle, x, y, width) + BUNDLE_GAP;

    draw_text(text_font, FOOTER, x, panel.y + panel.h - PANEL_PADDING - text_font.GetHeight(),
              TEXT_COLOR);
}

int BundlesRenderer::draw_bundle(const BundleDTO& bundle, int x, int y, int width) {
    const SDL2pp::Point name_size =
            draw_text(name_font, bundle.name, x, y, bundle.completed ? DONE_COLOR : TEXT_COLOR);
    const std::string status = bundle.completed ? COMPLETED_TEXT : bundle.note;
    draw_text(text_font, status, x + name_size.x + STATUS_GAP, y + LINE_GAP,
              bundle.completed ? DONE_COLOR : NOTE_COLOR);

    const int reward_y = y + name_size.y + LINE_GAP;
    draw_text(text_font, REWARD_PREFIX + bundle.reward, x, reward_y, TEXT_COLOR);

    const int entries_y = reward_y + text_font.GetHeight() + LINE_GAP;
    const int column_width = width / ENTRY_COLUMNS;
    int entry_y = entries_y;
    int row_height = ICON_SIZE;
    for (size_t i = 0; i < bundle.entries.size(); i++) {
        if (i > 0 && i % ENTRY_COLUMNS == 0) {
            entry_y += row_height + LINE_GAP;
            row_height = ICON_SIZE;
        }
        const int column_x = x + static_cast<int>(i % ENTRY_COLUMNS) * column_width;
        row_height = std::max(row_height, draw_entry(bundle.entries[i], column_x, entry_y,
                                                     column_width - ICON_GAP));
    }
    return entry_y + row_height - y;
}

int BundlesRenderer::draw_entry(const BundleEntryDTO& entry, int x, int y, int width) {
    int text_x = x;
    if (entry.item_id != Protocol_constants::ITEM_NONE) {
        const ItemTexture icon = texture_manager.get_item_texture(entry.item_id, entry.min_quality);
        icon.texture->SetColorMod(255, 255, 255);
        renderer.Copy(*icon.texture,
                      icon.has_source_rect ? SDL2pp::Optional<SDL2pp::Rect>(icon.source) :
                                             SDL2pp::NullOpt,
                      icon_area(icon, x, y));
        text_x += ICON_SIZE + ICON_GAP;
    }
    const bool done = entry.donated >= entry.required;
    std::string text = capitalized(entry.label);
    if (entry.required != SINGLE_STEP)
        text += " " + std::to_string(entry.donated) + COUNT_SEPARATOR +
                std::to_string(entry.required);
    const int text_width = std::max(1, x + width - text_x);
    const int text_height = draw_wrapped_text(text_font, text, text_x, y, text_width,
                                              done ? DONE_COLOR : TEXT_COLOR)
                                    .y;
    draw_bar(text_x, y + text_height + BAR_GAP, text_width, entry.donated, entry.required);
    return std::max(ICON_SIZE, text_height + BAR_GAP + BAR_HEIGHT);
}

SDL2pp::Rect BundlesRenderer::icon_area(const ItemTexture& icon, int x, int y) const {
    const int source_w = icon.has_source_rect ? icon.source.w : icon.texture->GetWidth();
    const int source_h = icon.has_source_rect ? icon.source.h : icon.texture->GetHeight();
    const int longest = std::max(source_w, source_h);
    const int target = std::min(ICON_SIZE, longest * ICON_MAX_UPSCALE);
    const int width = source_w * target / longest;
    const int height = source_h * target / longest;
    return SDL2pp::Rect(x + (ICON_SIZE - width) / 2, y + (ICON_SIZE - height) / 2, width, height);
}

void BundlesRenderer::draw_bar(int x, int y, int width, uint16_t donated, uint16_t required) {
    fill(SDL2pp::Rect(x, y, width, BAR_HEIGHT), BAR_BACKGROUND_COLOR);
    if (required == 0)
        return;
    const int filled = width * std::min(donated, required) / required;
    fill(SDL2pp::Rect(x, y, filled, BAR_HEIGHT), BAR_FILL_COLOR);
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

SDL2pp::Point BundlesRenderer::draw_wrapped_text(SDL2pp::Font& font, const std::string& text, int x,
                                                 int y, int width, SDL_Color color) {
    if (text.empty())
        return SDL2pp::Point(0, font.GetHeight());
    SDL2pp::Surface surface(TTF_RenderUTF8_Blended_Wrapped(font.Get(), text.c_str(), color,
                                                           static_cast<Uint32>(width)));
    SDL2pp::Texture texture(renderer, surface);
    const SDL2pp::Point size(texture.GetWidth(), texture.GetHeight());
    renderer.Copy(texture, SDL2pp::NullOpt, SDL2pp::Rect(x, y, size.x, size.y));
    return size;
}
