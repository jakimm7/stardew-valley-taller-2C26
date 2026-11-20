#ifndef DIALOGUE_RENDERER_H
#define DIALOGUE_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "../audio/sound_manager.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"

#include "i_renderer.h"

class DialogueRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    GameState& game_state;
    TextureManager& texture_manager;
    SoundManager& sound_manager;
    mutable SDL2pp::Font clock_font;
    bool& menu_open;
    bool& sound_settings_open;

    void render_background_chat() const;
    void render_npc_name_and_greeting(auto merchant) const;
    void render_escape_text() const;
    void render_merchant_commands(std::optional<MerchantDialog> merchant) const;
    void render_merchant_dialog() const;

    void render_gift_offer_message(const GiftOffer& offer, auto draw_text) const;
    void render_gift_offer_buttons(auto draw_text) const;
    void render_gift_offer(const GiftOffer& offer) const;

    void render_menu_background() const;
    void render_menu_options() const;
    void render_menu() const;

    void render_ss_title() const;
    void render_ss_plus_minus(int x, int y, const std::string& label) const;
    void render_ss_labels(auto draw_text) const;
    void render_ss_escape() const;
    void render_sound_settings() const;

public:
    DialogueRenderer(SDL2pp::Renderer& renderer, GameState& game_state,
                     TextureManager& texture_manager, SoundManager& sound_manager, bool& menu_open,
                     bool& sound_settings_open);

    void render() override;
};

#endif
