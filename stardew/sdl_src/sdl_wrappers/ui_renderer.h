#ifndef UI_RENDERER_H
#define UI_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "texture_manager.h"

class UIRenderer {
 private:
  SDL2pp::Renderer& renderer;
  TextureManager& texture_manager;

  void render_ui_bar(SDL2pp::Renderer& renderer,
                     TextureManager& texture_manager) const;
  void render_ui_clock(SDL2pp::Renderer& renderer,
                       TextureManager& texture_manager) const;

 public:
  UIRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager);
  ~UIRenderer() = default;

  void render_ui() const;
};

#endif
