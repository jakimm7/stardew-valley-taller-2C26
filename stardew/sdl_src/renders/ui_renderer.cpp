#include "ui_renderer.h"

#include <algorithm>
#include <array>
#include <optional>
#include <string>

#include <SDL2/SDL_ttf.h>

#include "../sdl_constants.h"

using namespace SDL_Constants;

UIRenderer::UIRenderer(int id, SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                       GameState& game_state, bool& menu_open):
        my_id(id),
        renderer(renderer),
        clock_font(CHAT_FONT_PATH, CLOCK_FONT_SIZE),
        texture_manager(texture_manager),
        game_state(game_state),
        menu_open(menu_open) {
    texture_manager.get_texture(EMPTY_BARS);
    texture_manager.get_texture(BARS);
    texture_manager.get_texture(CLOCK);
    texture_manager.get_texture(CLOCK_HAND);
};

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
    auto entities = game_state.get_copy();
    auto player = entities.find(my_id);
    if (player == entities.end())
        return;
    cutting_calc(player->second.energy, player->second.max_energy, SOURCE_HEIGHT_ENERGY,
                 SOURCE_X_ENERGY, SOURCE_Y_ENERGY, FRAME_SOURCE_WIDTH_ENERGY, SOURCE_WIDTH_ENERGY,
                 FRAME_SOURCE_HEIGHT_ENERGY);
}

void UIRenderer::render_ui_health_bar() const {
    auto entities = game_state.get_copy();
    auto player = entities.find(my_id);
    if (player == entities.end())
        return;
    cutting_calc(player->second.hp, player->second.max_hp, SOURCE_HEIGHT_HP, SOURCE_X_HP,
                 SOURCE_Y_HP, FRAME_SOURCE_WIDTH_HP, SOURCE_WIDTH_HP, FRAME_SOURCE_HEIGHT_HP);
}

void UIRenderer::render_entity_gold() const {
    auto entities = game_state.get_copy();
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
    const char* weekday = WEEKDAYS[(game_time.day - 1) % 7];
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

// El borrador queda abajo y los mensajes se apilan por encima, creciendo hacia arriba.
void UIRenderer::render_chat() const {
    int bottom_y = CHAT_BOTTOM_Y;

    const std::optional<std::string> draft = game_state.get_chat_draft();
    if (draft)
        bottom_y = render_chat_box("> " + *draft + "_", bottom_y) - CHAT_LINE_GAP;

    const std::vector<std::string> messages = game_state.get_chat_messages();
    for (auto message = messages.rbegin(); message != messages.rend(); ++message) {
        bottom_y = render_chat_box(*message, bottom_y) - CHAT_LINE_GAP;
    }
}

// Dibuja el texto con fondo, cortado en varias lineas si no entra en CHAT_MAX_WIDTH, apoyado
// sobre bottom_y (crece hacia arriba). Devuelve la y del borde de arriba del fondo.
int UIRenderer::render_chat_box(const std::string& text, int bottom_y) const {
    SDL2pp::Surface surface(TTF_RenderUTF8_Blended_Wrapped(clock_font.Get(), text.c_str(),
                                                           CHAT_COLOUR, CHAT_MAX_WIDTH));
    SDL2pp::Texture text_texture(renderer, surface);
    SDL2pp::Rect dst_rect(POS_X_CHAT, bottom_y - text_texture.GetHeight(), text_texture.GetWidth(),
                          text_texture.GetHeight());

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, 150);

    SDL2pp::Rect bg_rect(dst_rect.x - CHAT_BACKGROUND_PADDING, dst_rect.y - CHAT_BACKGROUND_PADDING,
                         dst_rect.w + (CHAT_BACKGROUND_PADDING * 2),
                         dst_rect.h + (CHAT_BACKGROUND_PADDING * 2));

    renderer.FillRect(bg_rect);
    renderer.Copy(text_texture, SDL2pp::NullOpt, dst_rect);
    return bg_rect.y;
}

void UIRenderer::render_menu_background() const {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(31, 24, 30, 235);
    renderer.FillRect(
            SDL2pp::Rect(MENU_DIALOG_X, MENU_DIALOG_Y, MENU_DIALOG_WIDTH, MENU_DIALOG_HEIGHT));
    renderer.SetDrawColor(236, 190, 96, 255);
    renderer.DrawRect(
            SDL2pp::Rect(MENU_DIALOG_X, MENU_DIALOG_Y, MENU_DIALOG_WIDTH, MENU_DIALOG_HEIGHT));
}

void UIRenderer::render_menu_options() const {
    const std::array<std::string, 4> options = {RETURN_GAME, MAKE_MULTIPLAYER, BACK_TO_LOBBY,
                                                EXIT_GAME};
    for (size_t index = 0; index < options.size(); ++index) {
        const int option_y =
                MENU_OPTION_Y + static_cast<int>(index) * (MENU_OPTION_HEIGHT + MENU_OPTION_GAP);
        renderer.SetDrawColor(74, 56, 61, 255);
        renderer.FillRect(
                SDL2pp::Rect(MENU_OPTION_X, option_y, MENU_OPTION_WIDTH, MENU_OPTION_HEIGHT));
        SDL2pp::Font font(CHAT_FONT_PATH, CLOCK_FONT_SIZE);
        SDL2pp::Texture option(renderer, font.RenderText_Blended(options[index], TEXT_COLOR));
        const int option_x = MENU_OPTION_X + (MENU_OPTION_WIDTH - option.GetWidth()) / 2;
        renderer.Copy(option, SDL2pp::NullOpt,
                      SDL2pp::Rect(option_x, option_y + 5, option.GetWidth(), option.GetHeight()));
    }
}

void UIRenderer::render_menu() const {
    render_menu_background();

    auto draw_centered_text = [this](const std::string& text, int y, int size, SDL_Color color) {
        SDL2pp::Font font(CHAT_FONT_PATH, size);
        SDL2pp::Texture texture(renderer, font.RenderText_Blended(text, color));
        const int x = MENU_DIALOG_X + (MENU_DIALOG_WIDTH - texture.GetWidth()) / 2;
        renderer.Copy(texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
    };

    render_menu_options();

    draw_centered_text(PAUSE, PAUSE_POS_Y, PAUSE_SIZE, TITLE_COLOR);

    const std::string code = game_state.get_multiplayer_code();
    if (!code.empty())
        draw_centered_text(MULTIPLAYER_CODE + code, MENU_DIALOG_Y + CODE_PADDING, CLOCK_FONT_SIZE,
                           TITLE_COLOR);
}

void UIRenderer::render() {
    render_ui_bar();
    render_ui_clock();
    render_ui_energy_bar();
    render_ui_health_bar();
    render_entity_gold();
    render_chat();
    if (menu_open)
        render_menu();
}
