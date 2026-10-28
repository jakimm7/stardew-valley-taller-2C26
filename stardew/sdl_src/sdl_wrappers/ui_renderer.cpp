#include "ui_renderer.h"

#include "../sdl_constants.h"

using namespace SDL_Constants;

UIRenderer::UIRenderer(SDL2pp::Renderer& renderer,
                       TextureManager& texture_manager)
    : renderer(renderer), texture_manager(texture_manager) {
  texture_manager.get_texture(BARS);
  texture_manager.get_texture(CLOCK);
};

void UIRenderer::render_ui_bar(SDL2pp::Renderer& renderer,
                               TextureManager& texture_manager) const {
  auto health_bar = texture_manager.get_texture(BARS);

  int pos_x = WINDOW_WIDTH - BAR_WIDTH - BAR_PADDING;
  int pos_y = WINDOW_HEIGHT - BAR_HEIGHT - BAR_PADDING;

  SDL2pp::Rect dst_rect(pos_x, pos_y, BAR_WIDTH, BAR_HEIGHT);

  renderer.Copy(*health_bar, SDL2pp::NullOpt, dst_rect);
}

void UIRenderer::render_ui_clock(SDL2pp::Renderer& renderer,
                                 TextureManager& texture_manager) const {
  auto clock = texture_manager.get_texture(CLOCK);

  int pos_x = WINDOW_WIDTH - CLOCK_WIDTH - CLOCK_PADDING;
  int pos_y = CLOCK_PADDING;

  SDL2pp::Rect dst_rect(pos_x, pos_y, CLOCK_WIDTH, CLOCK_HEIGHT);

  renderer.Copy(*clock, SDL2pp::NullOpt, dst_rect);
}

void UIRenderer::render_ui() const {
  render_ui_bar(renderer, texture_manager);
  render_ui_clock(renderer, texture_manager);
}
