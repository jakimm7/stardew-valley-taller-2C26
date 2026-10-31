#include "ui_renderer.h"

#include <algorithm>

#include "../sdl_constants.h"

using namespace SDL_Constants;

UIRenderer::UIRenderer(int id, SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                       GameState& game_state):
        my_id(id),
        renderer(renderer),
        clock_font(CHAT_FONT_PATH, CLOCK_FONT_SIZE),
        texture_manager(texture_manager),
        game_state(game_state) {
    texture_manager.get_texture(EMPTY_BARS);
    texture_manager.get_texture(BARS);
    texture_manager.get_texture(CLOCK);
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
    cutting_calc(player->second.energy, MAX_ENERGY, SOURCE_HEIGHT_ENERGY, SOURCE_X_ENERGY,
                 SOURCE_Y_ENERGY, FRAME_SOURCE_WIDTH_ENERGY, SOURCE_WIDTH_ENERGY,
                 FRAME_SOURCE_HEIGHT_ENERGY);
}

void UIRenderer::render_ui_health_bar() const {
    auto entities = game_state.get_copy();
    auto player = entities.find(my_id);
    if (player == entities.end())
        return;
    cutting_calc(player->second.hp, MAX_HP, SOURCE_HEIGHT_HP, SOURCE_X_HP, SOURCE_Y_HP,
                 FRAME_SOURCE_WIDTH_HP, SOURCE_WIDTH_HP, FRAME_SOURCE_HEIGHT_HP);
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
    SDL2pp::Rect day_rect(POS_X_CLOCK + clock_text_offset_x, POS_Y_CLOCK + clock_text_offset_y,
                          dt_texture.GetWidth(), dt_texture.GetHeight());
    renderer.Copy(dt_texture, SDL2pp::NullOpt, day_rect);
}

void UIRenderer::render_hand() const {
    auto hand = texture_manager.get_texture(CLOCK_HAND);
    GameTime game_time = game_state.get_time();

    int hora_calculo = game_time.hour;
    if (hora_calculo < 6) {
        hora_calculo += 24;
    }
    int minutos_desde_inicio = ((hora_calculo - 6) * 60) + game_time.minute;
    double progreso_dia = (double)minutos_desde_inicio / 1200.0;
    double grados_rotacion = progreso_dia * 180.0;

    // Para que este ordenada xq la foto original esta en diagonal
    double angulo_final = grados_rotacion + 225.0;

    int pivot_x = HAND_WIDTH - 2;
    int pivot_y = HAND_HEIGHT - 2;
    SDL2pp::Point centro_de_rotacion(pivot_x, pivot_y);

    SDL2pp::Rect dst_rect(POS_X_HAND_CLOCK, POS_Y_HAND_CLOCK, HAND_WIDTH, HAND_HEIGHT);
    renderer.Copy(*hand, SDL2pp::NullOpt, dst_rect, angulo_final, centro_de_rotacion,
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

// Esto no deberia tener un mensaje como parametro, sino que
// deberia tomarlo de un buffer de mensajes que se va llenando a
// medida que llegan mensajes del servidor.
// El mensaje deberia llegar por un metodo de GameState
/*
void UIRenderer::render_chat_text() {
  SDL_Color color_blanco = {255, 255, 255, 255};

  // aca iria un game_state.get_chat_message() o algo asi

  SDL2pp::Texture text_texture(renderer,
                               chat_font.RenderText_Solid(texto, color_blanco));

  int pos_x = 20;
  int pos_y = WINDOW_HEIGHT - 60;

  SDL2pp::Rect dst_rect(pos_x, pos_y, text_texture.GetWidth(),
                        text_texture.GetHeight());

  renderer.Copy(text_texture, SDL2pp::NullOpt, dst_rect);
}
*/
void UIRenderer::render() {
    render_ui_bar();
    render_ui_clock();
    render_ui_energy_bar();
    render_ui_health_bar();
    // render_chat_text();
}
