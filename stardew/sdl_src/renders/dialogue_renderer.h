#ifndef DIALOGUE_RENDERER_H
#define DIALOGUE_RENDERER_H

#include <SDL2pp/SDL2pp.hh>

#include "../audio/sound_manager.h"
#include "../sdl_wrappers/game_state.h"
#include "../sdl_wrappers/texture_manager.h"
#include "../sdl_wrappers/video_settings.h"

#include "i_renderer.h"

class DialogueRenderer: public IRenderer {
private:
    SDL2pp::Renderer& renderer;
    GameState& game_state;
    TextureManager& texture_manager;
    SoundManager& sound_manager;
    VideoSettings& video_settings;
    mutable SDL2pp::Font font;
    mutable SDL2pp::Font catalog_font;
    bool& menu_open;
    bool& sound_settings_open;

    void render_background_chat() const;
    void render_npc_name_and_greeting(auto merchant) const;
    void render_escape_text() const;
    void render_merchant_commands(std::optional<MerchantDialog> merchant) const;
    void render_merchant_catalog(const MerchantDialog& merchant) const;
    void render_catalog_text(const MerchantDialog& merchant, const SDL2pp::Rect& panel) const;
    void render_catalog_grid(const MerchantDialog& merchant, const SDL2pp::Rect& panel) const;
    int render_catalog_section(const std::string& title, uint8_t trade,
                               const std::vector<CatalogEntryDTO>& entries, int x, int y, int width,
                               std::vector<CatalogHitbox>& hitboxes) const;
    int catalog_entry_width(const CatalogEntryDTO& entry) const;
    void render_catalog_entry(const CatalogEntryDTO& entry, int x, int y) const;
    static std::string catalog_label(const std::string& name);
    ItemTexture catalog_icon(const CatalogEntryDTO& entry) const;
    int draw_catalog_text(const std::string& text, int x, int y, SDL_Color color) const;
    void render_merchant_dialog() const;

    void render_gift_offer_message(const GiftOffer& offer, auto draw_text) const;
    void render_gift_offer_buttons(auto draw_text) const;
    void render_gift_offer(const GiftOffer& offer) const;

    void render_menu_background() const;
    void render_menu_options() const;
    void render_menu() const;

    void render_config_title() const;
    void render_config_plus_minus(int x, int y, const std::string& label) const;
    void render_config_labels(auto draw_text) const;
    void render_config_escape() const;
    void render_config_settings() const;

public:
    DialogueRenderer(SDL2pp::Renderer& renderer, GameState& game_state,
                     TextureManager& texture_manager, SoundManager& sound_manager,
                     VideoSettings& video_settings, bool& menu_open, bool& sound_settings_open);

    void render() override;
};

#endif
