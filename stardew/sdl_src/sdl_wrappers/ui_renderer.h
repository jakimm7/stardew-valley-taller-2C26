#ifndef UI_RENDERER_H
#define UI_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "i_renderer.h"
#include "texture_manager.h"

class UIRenderer : public IRenderer {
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

  void render() override;
};

#endif
