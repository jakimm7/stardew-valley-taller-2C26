#ifndef UI_RENDERER_H
#define UI_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "game_state.h"
#include "i_renderer.h"
#include "texture_manager.h"

class UIRenderer : public IRenderer {
 private:
  int my_id;
  SDL2pp::Renderer& renderer;
  TextureManager& texture_manager;
  GameState& game_state;

  void render_ui_bar() const;
  void render_ui_energy_bar() const;
  void render_ui_health_bar() const;
  void render_ui_clock() const;

 public:
  UIRenderer(int id, SDL2pp::Renderer& renderer,
             TextureManager& texture_manager, GameState& game_state);
  ~UIRenderer() = default;

  void render() override;
};

#endif
