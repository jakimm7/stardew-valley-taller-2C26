#include "ui_renderer.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SDL2/SDL_ttf.h>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"
#include "../sdl_structs.h"

using namespace SDL_Constants;

namespace {
const std::map<uint8_t, std::string> HINT_TEXTS = {
        {Protocol_constants::HINT_TALK, "[Clic] Hablar"},
        {Protocol_constants::HINT_OPEN_CHEST, "[Clic] Abrir cofre"},
        {Protocol_constants::HINT_OPEN_GOLD_CHEST, "[E] Agarrar oro del cofre"},
        {Protocol_constants::HINT_SLEEP, "[Q] Dormir"},
        {Protocol_constants::HINT_MILK, "[Espacio] Ordeñar"},
        {Protocol_constants::HINT_GIFT, "[Clic] Regalar el ítem seleccionado"},
        {Protocol_constants::HINT_COMMUNITY_CENTER,
         "[C] Ver sets   [F] Donar ítem   [G] Donar oro   [I] Empezar pelea   [R] Reclamar"},
};
const std::string UNCONSCIOUS_NOTICE = "Te desmayaste: esperá al día siguiente";
}  // namespace

UIRenderer::UIRenderer(int id, SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                       GameState& game_state):
        my_id(id),
        renderer(renderer),
        clock_font(CLOCK_FONT_PATH, CLOCK_FONT_SIZE),
        chat_font(CHAT_FONT_PATH, CHAT_FONT_SIZE),
        texture_manager(texture_manager),
        game_state(game_state) {};

void UIRenderer::cutting_calc(int current_value, int max_value, int source_height, int source_x,
                              int source_y, int frame_source_width, int source_width,
                              int frame_source_height) const {
    current_value = std::clamp(current_value, 0, max_value);
    int current_fill = (current_value * source_height) / max_value;
    if (current_fill == 0)
        return;

    auto fill_texture = texture_manager.get_texture(BARS);

    int empty_pixels = source_height - current_fill;
    SDL2pp::Rect src_rect(source_x, source_y + empty_pixels, source_width, current_fill);
    // Calculo de la posición y tamaño del rectángulo de destino para la barra
    int fill_x = FRAME_X + (source_x * BAR_WIDTH) / frame_source_width - 2;
    int fill_width = (source_width * BAR_WIDTH) / frame_source_width;
    int fill_height = (current_fill * BAR_HEIGHT) / frame_source_height;
    int fill_bottom = FRAME_Y + (source_y + source_height) * BAR_HEIGHT / frame_source_height;
    int fill_y = fill_bottom - fill_height;

    SDL2pp::Rect dst_rect(fill_x, fill_y, fill_width, fill_height);
    renderer.Copy(*fill_texture, src_rect, dst_rect);
}

void UIRenderer::render_ui_bar() const {
    auto health_bar = texture_manager.get_texture(EMPTY_BARS);

    int pos_x = WINDOW_WIDTH - BAR_WIDTH - BAR_PADDING;
    int pos_y = WINDOW_HEIGHT - BAR_HEIGHT - BAR_PADDING;

    SDL2pp::Rect dst_rect(pos_x, pos_y, BAR_WIDTH, BAR_HEIGHT);

    renderer.Copy(*health_bar, SDL2pp::NullOpt, dst_rect);
}

void UIRenderer::render_ui_energy_bar() const {
    const auto& entities = game_state.get_entities();
    auto player = entities.find(my_id);
    if (player == entities.end())
        return;
    cutting_calc(player->second.energy, player->second.max_energy, SOURCE_HEIGHT_ENERGY,
                 SOURCE_X_ENERGY, SOURCE_Y_ENERGY, FRAME_SOURCE_WIDTH_ENERGY, SOURCE_WIDTH_ENERGY,
                 FRAME_SOURCE_HEIGHT_ENERGY);
}

void UIRenderer::render_ui_health_bar() const {
    const auto& entities = game_state.get_entities();
    auto player = entities.find(my_id);
    if (player == entities.end())
        return;
    cutting_calc(player->second.hp, player->second.max_hp, SOURCE_HEIGHT_HP, SOURCE_X_HP,
                 SOURCE_Y_HP, FRAME_SOURCE_WIDTH_HP, SOURCE_WIDTH_HP, FRAME_SOURCE_HEIGHT_HP);
}

void UIRenderer::render_entity_gold() const {
    const auto& entities = game_state.get_entities();
    auto player = entities.find(my_id);
    if (player == entities.end())
        return;

    std::string gold_text = std::to_string(player->second.gold);
    if (gold_text.size() > CLOCK_GOLD_SLOTS)
        gold_text = gold_text.substr(gold_text.size() - CLOCK_GOLD_SLOTS);

    for (size_t digit_index = 0; digit_index < gold_text.size(); ++digit_index) {
        const char digit = gold_text[gold_text.size() - 1 - digit_index];
        SDL2pp::Texture digit_texture(
                renderer, clock_font.RenderText_Solid(std::string(1, digit), TEXT_COLOR_CLOCK));
        const int slot_index = CLOCK_GOLD_SLOTS - 1 - static_cast<int>(digit_index);
        const int slot_x =
                POS_X_CLOCK + CLOCK_GOLD_FIRST_SLOT_X + slot_index * CLOCK_GOLD_SLOT_WIDTH;
        const int digit_x = slot_x + (CLOCK_GOLD_SLOT_WIDTH - digit_texture.GetWidth()) / 2;
        SDL2pp::Rect dst_rect(digit_x, POS_Y_CLOCK + CLOCK_GOLD_TEXT_OFFSET_Y,
                              digit_texture.GetWidth(), digit_texture.GetHeight());
        renderer.Copy(digit_texture, SDL2pp::NullOpt, dst_rect);
    }
}

std::string UIRenderer::calc_time_text() const {
    GameTime game_time = game_state.get_time();

    int display_hour = game_time.hour % 12;
    if (display_hour == 0)
        display_hour = 12;
    std::string meridiem = game_time.hour < 12 ? AM_STR : PM_STR;
    std::string minute = std::to_string(game_time.minute);
    if (game_time.minute < 10)
        minute = "0" + minute;
    std::string time_text = std::to_string(display_hour) + ":" + minute + " " + meridiem;

    return time_text;
}

std::string UIRenderer::calc_day_text() const {
    GameTime game_time = game_state.get_time();
    const unsigned int day = std::max<unsigned int>(1, game_time.day);
    const char* weekday = WEEKDAYS[(day - 1) % 7];
    return std::string(weekday) + " " + std::to_string(game_time.day);
}

void UIRenderer::render_day_and_time(std::string text, int clock_text_offset_x,
                                     int clock_text_offset_y) const {
    SDL2pp::Texture dt_texture(renderer, clock_font.RenderText_Blended(text, TEXT_COLOR_CLOCK));
    SDL2pp::Rect dt_rect(POS_X_CLOCK + clock_text_offset_x, POS_Y_CLOCK + clock_text_offset_y,
                         dt_texture.GetWidth(), dt_texture.GetHeight());
    renderer.Copy(dt_texture, SDL2pp::NullOpt, dt_rect);
}

void UIRenderer::render_hand() const {
    auto hand = texture_manager.get_texture(CLOCK_HAND);
    GameTime game_time = game_state.get_time();

    int hour = game_time.hour;
    if (hour < 6) {
        hour += 24;
    }
    int minutes = ((hour - 6) * 60) + game_time.minute;
    double day_progress = (double)minutes / 1200.0;
    double deegres = day_progress * 180.0;

    // Para que este ordenada xq la foto original esta en diagonal
    double final_deegre = deegres + 225.0;

    int pivot_x = HAND_WIDTH - 2;
    int pivot_y = HAND_HEIGHT - 2;
    SDL2pp::Point centro_de_rotacion(pivot_x, pivot_y);

    SDL2pp::Rect dst_rect(POS_X_HAND_CLOCK, POS_Y_HAND_CLOCK, HAND_WIDTH, HAND_HEIGHT);
    renderer.Copy(*hand, SDL2pp::NullOpt, dst_rect, final_deegre, centro_de_rotacion,
                  SDL_FLIP_NONE);
}

void UIRenderer::render_ui_clock() const {
    auto clock = texture_manager.get_texture(CLOCK);
    SDL2pp::Rect dst_rect(POS_X_CLOCK, POS_Y_CLOCK, CLOCK_WIDTH, CLOCK_HEIGHT);
    renderer.Copy(*clock, SDL2pp::NullOpt, dst_rect);

    std::string time_text = calc_time_text();
    render_day_and_time(time_text, CLOCK_TEXT_OFFSET_X, CLOCK_TIME_TEXT_OFFSET_Y);

    std::string day_text = calc_day_text();
    render_day_and_time(day_text, CLOCK_TEXT_OFFSET_X, CLOCK_DAY_TEXT_OFFSET_Y);

    render_hand();
}

SDL2pp::Texture UIRenderer::chat_text(const std::string& text, SDL_Color colour,
                                      int wrap_width) const {
    SDL2pp::Surface surface(TTF_RenderUTF8_Blended_Wrapped(
            chat_font.Get(), text.empty() ? " " : text.c_str(), colour, wrap_width));
    return SDL2pp::Texture(renderer, surface);
}

Uint8 UIRenderer::chat_alpha(const ChatMessage& message, bool chat_open) const {
    if (chat_open)
        return 255;
    const auto age = std::chrono::duration_cast<std::chrono::milliseconds>(
                             std::chrono::steady_clock::now() - message.created_at)
                             .count();
    if (age >= CHAT_VISIBLE_MS)
        return 0;
    if (age <= CHAT_VISIBLE_MS - CHAT_FADE_MS)
        return 255;
    return static_cast<Uint8>(255 * (CHAT_VISIBLE_MS - age) / CHAT_FADE_MS);
}

void UIRenderer::render_chat() const {
    struct ChatLine {
        std::optional<SDL2pp::Texture> sender;
        SDL2pp::Texture text;
        Uint8 alpha;
    };

    const std::optional<std::string> draft = game_state.get_chat_draft();
    const bool chat_open = draft.has_value();
    const std::vector<ChatMessage> history = game_state.get_chat_messages();
    const size_t max_lines = chat_open ? CHAT_HISTORY_SIZE : CHAT_VISIBLE_LINES;

    std::vector<ChatLine> lines;
    const size_t first = history.size() > max_lines ? history.size() - max_lines : 0;
    for (size_t i = first; i < history.size(); i++) {
        const ChatMessage& message = history[i];
        const Uint8 alpha = chat_alpha(message, chat_open);
        if (alpha == 0)
            continue;
        if (message.sender.empty()) {
            lines.push_back({std::nullopt,
                             chat_text(message.text, CHAT_SYSTEM_COLOUR, CHAT_TEXT_WIDTH), alpha});
            continue;
        }
        SDL2pp::Texture sender = chat_text(
                message.sender + ": ",
                message.is_own ? CHAT_OWN_SENDER_COLOUR :
                                 (message.is_private ? CHAT_PRIVATE_COLOUR : CHAT_SENDER_COLOUR),
                CHAT_TEXT_WIDTH);
        const int text_width = std::max(1, CHAT_TEXT_WIDTH - sender.GetWidth());
        SDL2pp::Texture text = chat_text(message.text, CHAT_TEXT_COLOUR, text_width);
        lines.push_back({std::move(sender), std::move(text), alpha});
    }
    std::optional<SDL2pp::Texture> draft_line;
    if (chat_open)
        draft_line = chat_text("> " + *draft + "_", CHAT_DRAFT_COLOUR, CHAT_TEXT_WIDTH);
    if (lines.empty() && !draft_line)
        return;

    auto line_height = [](const ChatLine& line) {
        return std::max(line.text.GetHeight(), line.sender ? line.sender->GetHeight() : 0) +
               CHAT_LINE_GAP;
    };
    int content_height = draft_line ? draft_line->GetHeight() : -CHAT_LINE_GAP;
    for (const ChatLine& line: lines) content_height += line_height(line);
    while (!lines.empty() && content_height > CHAT_PANEL_MAX_HEIGHT - 2 * CHAT_PANEL_PADDING) {
        content_height -= line_height(lines.front());
        lines.erase(lines.begin());
    }
    if (lines.empty() && !draft_line)
        return;

    Uint8 panel_alpha = draft_line ? 255 : 0;
    for (const ChatLine& line: lines) panel_alpha = std::max(panel_alpha, line.alpha);

    const int panel_height = content_height + 2 * CHAT_PANEL_PADDING;
    const SDL2pp::Rect panel(POS_X_CHAT, POS_Y_CHAT - panel_height, CHAT_PANEL_WIDTH, panel_height);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(CHAT_BORDER_COLOUR.r, CHAT_BORDER_COLOUR.g, CHAT_BORDER_COLOUR.b,
                          panel_alpha * CHAT_BORDER_COLOUR.a / 255);
    renderer.FillRect(SDL2pp::Rect(panel.x - CHAT_PANEL_BORDER, panel.y - CHAT_PANEL_BORDER,
                                   panel.w + 2 * CHAT_PANEL_BORDER,
                                   panel.h + 2 * CHAT_PANEL_BORDER));
    renderer.SetDrawColor(CHAT_PANEL_COLOUR.r, CHAT_PANEL_COLOUR.g, CHAT_PANEL_COLOUR.b,
                          panel_alpha * CHAT_PANEL_COLOUR.a / 255);
    renderer.FillRect(panel);

    int y = panel.y + CHAT_PANEL_PADDING;
    const int x = panel.x + CHAT_PANEL_PADDING;
    for (ChatLine& line: lines) {
        int text_x = x;
        if (line.sender) {
            line.sender->SetAlphaMod(line.alpha);
            renderer.Copy(*line.sender, SDL2pp::NullOpt,
                          SDL2pp::Rect(x, y, line.sender->GetWidth(), line.sender->GetHeight()));
            text_x += line.sender->GetWidth();
        }
        line.text.SetAlphaMod(line.alpha);
        renderer.Copy(line.text, SDL2pp::NullOpt,
                      SDL2pp::Rect(text_x, y, line.text.GetWidth(), line.text.GetHeight()));
        y += std::max(line.text.GetHeight(), line.sender ? line.sender->GetHeight() : 0) +
             CHAT_LINE_GAP;
    }
    if (draft_line)
        renderer.Copy(*draft_line, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, draft_line->GetWidth(), draft_line->GetHeight()));
}

void UIRenderer::render_interaction_hint() const {
    std::string text = UNCONSCIOUS_NOTICE;
    if (!game_state.is_unconscious(my_id)) {
        auto hint = HINT_TEXTS.find(game_state.get_interaction_hint());
        if (hint == HINT_TEXTS.end())
            return;
        text = hint->second;
    }
    SDL2pp::Texture text_texture(renderer, chat_font.RenderUTF8_Blended(text, HINT_TEXT_COLOR));
    const int width = text_texture.GetWidth();
    const int height = text_texture.GetHeight();
    const SDL2pp::Rect dst_rect((WINDOW_WIDTH - width) / 2,
                                POS_Y_INVENTORY_BAR - HINT_MARGIN_Y - height, width, height);

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(HINT_BACKGROUND_COLOR.r, HINT_BACKGROUND_COLOR.g, HINT_BACKGROUND_COLOR.b,
                          HINT_BACKGROUND_COLOR.a);
    renderer.FillRect(SDL2pp::Rect(
            dst_rect.x - HINT_BACKGROUND_PADDING, dst_rect.y - HINT_BACKGROUND_PADDING,
            width + 2 * HINT_BACKGROUND_PADDING, height + 2 * HINT_BACKGROUND_PADDING));
    renderer.Copy(text_texture, SDL2pp::NullOpt, dst_rect);
}

void UIRenderer::render() {
    render_ui_bar();
    render_ui_clock();
    render_ui_energy_bar();
    render_ui_health_bar();
    render_entity_gold();
    render_chat();
    render_interaction_hint();
}
