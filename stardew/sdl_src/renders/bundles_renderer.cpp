#include "bundles_renderer.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include <SDL2/SDL_ttf.h>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace SDL_Constants;

BundlesRenderer::BundlesRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                                 GameState& game_state):
        renderer(renderer),
        texture_manager(texture_manager),
        game_state(game_state),
        title_font(SDL_Constants::CHAT_FONT_PATH, TITLE_FONT_SIZE),
        name_font(SDL_Constants::CHAT_FONT_PATH, NAME_FONT_SIZE),
        text_font(SDL_Constants::CHAT_FONT_PATH, TEXT_FONT_SIZE) {}

std::string BundlesRenderer::capitalized(std::string text) {
    if (!text.empty())
        text.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(text.front())));
    return text;
}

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
        y += draw_bundle(bundle, x, y, width) - BUNDLE_GAP;

    draw_text(text_font, FOOTER, x,
              panel.y + panel.h - PANEL_PADDING_BUNDLES - text_font.GetHeight(),
              TEXT_COLOR_BUNDLES);
}

int BundlesRenderer::draw_bundle(const BundleDTO& bundle, int x, int y, int width) {
    const SDL2pp::Point name_size = draw_text(name_font, bundle.name, x, y,
                                              bundle.completed ? DONE_COLOR : TEXT_COLOR_BUNDLES);
    const std::string status = bundle.completed ? COMPLETED_TEXT : bundle.note;
    const SDL2pp::Point status_size =
            draw_text(text_font, status, x + name_size.x + STATUS_GAP, y + LINE_GAP_BUNDLES,
                      bundle.completed ? DONE_COLOR : NOTE_COLOR);
    SDL2pp::Texture reward(renderer, text_font.RenderUTF8_Blended(REWARD_PREFIX + bundle.reward,
                                                                  TEXT_COLOR_BUNDLES));
    const int reward_x = x + name_size.x + STATUS_GAP + status_size.x + STATUS_GAP;
    const int header_height = std::max(name_size.y, status_size.y);
    int entries_y = y + header_height + LINE_GAP_BUNDLES;
    if (reward_x + reward.GetWidth() <= x + width) {
        renderer.Copy(reward, SDL2pp::NullOpt,
                      SDL2pp::Rect(reward_x, y + (header_height - reward.GetHeight()) / 2,
                                   reward.GetWidth(), reward.GetHeight()));
    } else {
        renderer.Copy(reward, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, entries_y, reward.GetWidth(), reward.GetHeight()));
        entries_y += reward.GetHeight() + LINE_GAP_BUNDLES;
    }
    const int column_width = width / ENTRY_COLUMNS;
    int entry_y = entries_y;
    int row_height = ICON_SIZE;
    for (size_t i = 0; i < bundle.entries.size(); i++) {
        if (i > 0 && i % ENTRY_COLUMNS == 0) {
            entry_y += row_height + LINE_GAP_BUNDLES;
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
                                              done ? DONE_COLOR : TEXT_COLOR_BUNDLES)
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
    fill(SDL2pp::Rect(x, y, width, BAR_HEIGHT_BUNDLES), BAR_BACKGROUND_COLOR);
    if (required == 0)
        return;
    const int filled = width * std::min(donated, required) / required;
    fill(SDL2pp::Rect(x, y, filled, BAR_HEIGHT_BUNDLES), BAR_FILL_COLOR);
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
