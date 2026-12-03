#ifndef UI_RENDERER_H
#define UI_RENDERER_H

#include <SDL2pp/Font.hh>

#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "i_renderer.h"

class UIRenderer: public IRenderer {
private:
    int my_id;
    SDL2pp::Renderer& renderer;
    mutable SDL2pp::Font clock_font;
    mutable SDL2pp::Font chat_font;
    TextureManager& texture_manager;
    GameState& game_state;

    void cutting_calc(int current_value, int max_value, int source_height, int source_x,
                      int source_y, int frame_source_width, int source_width,
                      int frame_source_height) const;
    void render_ui_bar() const;
    void render_ui_energy_bar() const;
    void render_ui_health_bar() const;
    void render_entity_gold() const;

    std::string calc_day_text() const;
    std::string calc_time_text() const;
    void render_day_and_time(std::string text, int clock_text_offset_x,
                             int clock_text_offset_y) const;

    void render_clock_hand() const;
    void render_ui_clock() const;

    void render_chat() const;
    SDL2pp::Texture chat_text(const std::string& text, SDL_Color colour, int wrap_width) const;
    Uint8 chat_alpha(const ChatMessage& message, bool chat_open) const;

    void check_for_unconscious_hint(std::string text);
    void render_interaction_hint() const;

public:
    UIRenderer(int id, SDL2pp::Renderer& renderer, TextureManager& texture_manager,
               GameState& game_state);
    ~UIRenderer() = default;

    void render() override;
};

#endif
