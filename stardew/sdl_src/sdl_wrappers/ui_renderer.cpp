#include "ui_renderer.h"

#include <algorithm>

#include "../sdl_constants.h"

using namespace SDL_Constants;

UIRenderer::UIRenderer(int id, SDL2pp::Renderer& renderer,
                       TextureManager& texture_manager, GameState& game_state)
    : my_id(id),
      renderer(renderer),
      texture_manager(texture_manager),
      game_state(game_state) {
  texture_manager.get_texture(EMPTY_BARS);
  texture_manager.get_texture(CLOCK);
};

void UIRenderer::render_ui_bar() const {
  auto health_bar = texture_manager.get_texture(EMPTY_BARS);

  int pos_x = WINDOW_WIDTH - BAR_WIDTH - BAR_PADDING;
  int pos_y = WINDOW_HEIGHT - BAR_HEIGHT - BAR_PADDING;

  SDL2pp::Rect dst_rect(pos_x, pos_y, BAR_WIDTH, BAR_HEIGHT);

  renderer.Copy(*health_bar, SDL2pp::NullOpt, dst_rect);
}

void UIRenderer::render_ui_energy_bar() const {}

void UIRenderer::render_ui_health_bar() const {
  auto entities = game_state.get_copy();
  auto player = entities.find(my_id);
  if (player == entities.end()) return;

  constexpr int MAX_HP = 100;
  constexpr int SOURCE_X = 29;
  constexpr int SOURCE_Y = 22;
  constexpr int SOURCE_WIDTH = 11;
  constexpr int SOURCE_HEIGHT = 94;
  constexpr int FRAME_SOURCE_WIDTH = 43;
  constexpr int FRAME_SOURCE_HEIGHT = 119;

  int current_hp = std::clamp(player->second.hp, 0, MAX_HP);

  auto fill_texture = texture_manager.get_texture(BARS);

  int current_fill_h = (current_hp * SOURCE_HEIGHT) / MAX_HP;
  if (current_fill_h == 0) return;

  int empty_pixels = SOURCE_HEIGHT - current_fill_h;
  SDL2pp::Rect src_rect(SOURCE_X, SOURCE_Y + empty_pixels, SOURCE_WIDTH,
                        current_fill_h);

  int frame_x = WINDOW_WIDTH - BAR_WIDTH - BAR_PADDING;
  int frame_y = WINDOW_HEIGHT - BAR_HEIGHT - BAR_PADDING;
  int fill_x = frame_x + (SOURCE_X * BAR_WIDTH) / FRAME_SOURCE_WIDTH;
  int fill_width = (SOURCE_WIDTH * BAR_WIDTH) / FRAME_SOURCE_WIDTH;
  int fill_height = (current_fill_h * BAR_HEIGHT) / FRAME_SOURCE_HEIGHT;
  int fill_bottom = frame_y + (SOURCE_Y + SOURCE_HEIGHT) * BAR_HEIGHT /
                                      FRAME_SOURCE_HEIGHT;
  int fill_y = fill_bottom - fill_height;

  SDL2pp::Rect dst_rect(fill_x, fill_y, fill_width, fill_height);

  renderer.Copy(*fill_texture, src_rect, dst_rect);
}

void UIRenderer::render_ui_clock() const {
  auto clock = texture_manager.get_texture(CLOCK);

  int pos_x = WINDOW_WIDTH - CLOCK_WIDTH - CLOCK_PADDING;
  int pos_y = CLOCK_PADDING;

  SDL2pp::Rect dst_rect(pos_x, pos_y, CLOCK_WIDTH, CLOCK_HEIGHT);

  renderer.Copy(*clock, SDL2pp::NullOpt, dst_rect);
}

void UIRenderer::render() {
  render_ui_bar();
  render_ui_clock();
  render_ui_health_bar();
}
