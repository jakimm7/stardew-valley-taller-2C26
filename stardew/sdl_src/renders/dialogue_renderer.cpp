#include "dialogue_renderer.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include <SDL2/SDL_ttf.h>

#include "../sdl_constants.h"

using namespace SDL_Constants;

DialogueRenderer::DialogueRenderer(SDL2pp::Renderer& renderer, GameState& game_state,
                                   TextureManager& texture_manager, SoundManager& sound_manager,
                                   VideoSettings& video_settings, bool& menu_open,
                                   bool& sound_settings_open):
        renderer(renderer),
        game_state(game_state),
        texture_manager(texture_manager),
        sound_manager(sound_manager),
        video_settings(video_settings),
        font(CHAT_FONT_PATH, CHAT_FONT_SIZE),
        catalog_font(CHAT_FONT_PATH, CHAT_FONT_SIZE),
        menu_open(menu_open),
        sound_settings_open(sound_settings_open) {
    catalog_font.SetStyle(TTF_STYLE_BOLD);
}

void DialogueRenderer::render_background_chat() const {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(31, 24, 30, 235);
    renderer.FillRect(SDL2pp::Rect(MERCHANT_DIALOG_X, MERCHANT_DIALOG_Y, MERCHANT_DIALOG_WIDTH,
                                   MERCHANT_DIALOG_HEIGHT));
    renderer.SetDrawColor(236, 190, 96, 255);
    renderer.DrawRect(SDL2pp::Rect(MERCHANT_DIALOG_X, MERCHANT_DIALOG_Y, MERCHANT_DIALOG_WIDTH,
                                   MERCHANT_DIALOG_HEIGHT));
}

void DialogueRenderer::render_npc_name_and_greeting(auto merchant) const {
    SDL2pp::Texture title(renderer, font.RenderText_Blended(merchant->name, TITLE_COLOR));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING,
                               MERCHANT_DIALOG_Y + MERCHANT_DIALOG_PADDING, title.GetWidth(),
                               title.GetHeight()));

    SDL2pp::Texture greeting(renderer, font.RenderText_Blended(merchant->greeting, TEXT_COLOR));
    renderer.Copy(greeting, SDL2pp::NullOpt,
                  SDL2pp::Rect(MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING, MERCHANT_DIALOG_Y + 70,
                               greeting.GetWidth(), greeting.GetHeight()));
}
void DialogueRenderer::render_escape_text() const {
    SDL2pp::Texture close_text(renderer, font.RenderText_Blended("ESC para cerrar", TEXT_COLOR));
    renderer.Copy(close_text, SDL2pp::NullOpt,
                  SDL2pp::Rect(MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING,
                               MERCHANT_DIALOG_Y + MERCHANT_DIALOG_HEIGHT - 45,
                               close_text.GetWidth(), close_text.GetHeight()));
}

void DialogueRenderer::render_merchant_commands(std::optional<MerchantDialog> merchant) const {
    for (size_t index = 0; index < merchant->commands.size(); ++index) {
        const int command_y = MERCHANT_DIALOG_COMMAND_Y +
                              static_cast<int>(index) * (MERCHANT_DIALOG_COMMAND_HEIGHT +
                                                         MERCHANT_DIALOG_COMMAND_GAP);
        renderer.SetDrawColor(74, 56, 61, 255);
        renderer.FillRect(SDL2pp::Rect(MERCHANT_DIALOG_COMMAND_X, command_y,
                                       MERCHANT_DIALOG_COMMAND_WIDTH,
                                       MERCHANT_DIALOG_COMMAND_HEIGHT));
        SDL2pp::Texture command(renderer,
                                font.RenderText_Blended(merchant->commands[index], TEXT_COLOR));
        renderer.Copy(command, SDL2pp::NullOpt,
                      SDL2pp::Rect(MERCHANT_DIALOG_COMMAND_X + MERCHANT_DIALOG_PADDING,
                                   command_y + 5, command.GetWidth(), command.GetHeight()));
    }
}

void DialogueRenderer::render_merchant_dialog() const {
    const auto merchant = game_state.get_merchant_dialog();
    if (!merchant)
        return;

    render_background_chat();
    render_npc_name_and_greeting(merchant);
    render_merchant_commands(merchant);
    render_escape_text();
    if (merchant->catalog)
        render_merchant_catalog(*merchant);
}

void DialogueRenderer::render_merchant_catalog(const MerchantDialog& merchant) const {
    const SDL2pp::Rect panel(MERCHANT_DIALOG_X, MERCHANT_CATALOG_Y, MERCHANT_DIALOG_WIDTH,
                             MERCHANT_SUBCATALOG_HEIGHT);
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(31, 24, 30, 235);
    renderer.FillRect(panel);
    renderer.SetDrawColor(236, 190, 96, 255);
    renderer.DrawRect(panel);

    if (merchant.catalog_entries.empty())
        render_catalog_text(merchant, panel);
    else
        render_catalog_grid(merchant, panel);
}

void DialogueRenderer::render_catalog_text(const MerchantDialog& merchant,
                                           const SDL2pp::Rect& panel) const {
    const int text_x = panel.x + MERCHANT_DIALOG_PADDING;
    const int text_y = panel.y + MERCHANT_DIALOG_PADDING;
    const int text_width = panel.w - 2 * MERCHANT_DIALOG_PADDING;
    const int text_height = panel.h - 2 * MERCHANT_DIALOG_PADDING;
    const std::string text = merchant.catalog->empty() ? " " : *merchant.catalog;
    SDL2pp::Surface surface(TTF_RenderUTF8_Blended_Wrapped(font.Get(), text.c_str(), TEXT_COLOR,
                                                           static_cast<Uint32>(text_width)));
    SDL2pp::Texture texture(renderer, surface);
    const int max_scroll = std::max(0, texture.GetHeight() - text_height);
    game_state.set_merchant_catalog_scroll_max(merchant.id, max_scroll);
    renderer.SetClipRect(SDL2pp::Rect(text_x, text_y, text_width, text_height));
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(text_x, text_y - std::min(merchant.catalog_scroll, max_scroll),
                               texture.GetWidth(), texture.GetHeight()));
    renderer.SetClipRect();
}

void DialogueRenderer::render_catalog_grid(const MerchantDialog& merchant,
                                           const SDL2pp::Rect& panel) const {
    const SDL2pp::Rect content(
            panel.x + MERCHANT_CATALOG_PADDING, panel.y + MERCHANT_CATALOG_PADDING,
            panel.w - 2 * MERCHANT_CATALOG_PADDING, panel.h - 2 * MERCHANT_CATALOG_PADDING);
    renderer.SetClipRect(content);
    const int top = content.y - merchant.catalog_scroll;
    std::vector<CatalogHitbox> hitboxes;
    int y = render_catalog_section(MERCHANT_CATALOG_SELLS_TITLE, Protocol_constants::CATALOG_SELLS,
                                   merchant.catalog_entries, content.x, top, content.w, hitboxes);
    y = render_catalog_section(MERCHANT_CATALOG_BUYS_TITLE, Protocol_constants::CATALOG_BUYS,
                               merchant.catalog_entries, content.x, y, content.w, hitboxes);
    renderer.SetClipRect();
    std::erase_if(hitboxes, [&content](const CatalogHitbox& hitbox) {
        return hitbox.area.y < content.y || hitbox.area.y + hitbox.area.h > content.y + content.h;
    });
    game_state.set_merchant_catalog_scroll_max(merchant.id, (y - top) - content.h);
    game_state.set_merchant_catalog_hitboxes(merchant.id, std::move(hitboxes));
}

int DialogueRenderer::render_catalog_section(const std::string& title, uint8_t trade,
                                             const std::vector<CatalogEntryDTO>& entries, int x,
                                             int y, int width,
                                             std::vector<CatalogHitbox>& hitboxes) const {
    std::vector<CatalogEntryDTO> section;
    std::copy_if(entries.begin(), entries.end(), std::back_inserter(section),
                 [trade](const CatalogEntryDTO& entry) { return entry.trade == trade; });
    if (section.empty())
        return y;

    draw_catalog_text(title, x, y, TITLE_COLOR);
    const int first_x = x + MERCHANT_CATALOG_TITLE_WIDTH;
    int entry_x = first_x;
    for (const CatalogEntryDTO& entry: section) {
        const int entry_width = catalog_entry_width(entry);
        if (entry_x > first_x && entry_x + entry_width > x + width) {
            entry_x = first_x;
            y += MERCHANT_CATALOG_ROW_HEIGHT;
        }
        render_catalog_entry(entry, entry_x, y);
        hitboxes.push_back(CatalogHitbox{
                .area = SDL2pp::Rect(entry_x, y, entry_width, MERCHANT_CATALOG_ROW_HEIGHT),
                .entry = entry});
        entry_x += entry_width + MERCHANT_CATALOG_ENTRY_GAP;
    }
    return y + MERCHANT_CATALOG_ROW_HEIGHT;
}

int DialogueRenderer::catalog_entry_width(const CatalogEntryDTO& entry) const {
    return MERCHANT_CATALOG_ICON_SIZE + MERCHANT_CATALOG_GAP +
           catalog_font.GetSizeText(catalog_label(entry.name)).x + MERCHANT_CATALOG_GAP +
           MERCHANT_CATALOG_COIN_SIZE + MERCHANT_CATALOG_GAP +
           catalog_font.GetSizeText(std::to_string(entry.price)).x;
}

void DialogueRenderer::render_catalog_entry(const CatalogEntryDTO& entry, int x, int y) const {
    const int icon_y = y + (MERCHANT_CATALOG_ROW_HEIGHT - MERCHANT_CATALOG_ICON_SIZE) / 2;
    const ItemTexture icon = catalog_icon(entry);
    icon.texture->SetColorMod(255, 255, 255);
    renderer.Copy(
            *icon.texture,
            icon.has_source_rect ? SDL2pp::Optional<SDL2pp::Rect>(icon.source) : SDL2pp::NullOpt,
            SDL2pp::Rect(x, icon_y, MERCHANT_CATALOG_ICON_SIZE, MERCHANT_CATALOG_ICON_SIZE));

    int text_x = x + MERCHANT_CATALOG_ICON_SIZE + MERCHANT_CATALOG_GAP;
    text_x += draw_catalog_text(catalog_label(entry.name), text_x, y, TEXT_COLOR) +
              MERCHANT_CATALOG_GAP;

    const int coin_y = y + (MERCHANT_CATALOG_ROW_HEIGHT - MERCHANT_CATALOG_COIN_SIZE) / 2;
    renderer.Copy(
            *texture_manager.get_texture(PATH_COIN), SDL2pp::NullOpt,
            SDL2pp::Rect(text_x, coin_y, MERCHANT_CATALOG_COIN_SIZE, MERCHANT_CATALOG_COIN_SIZE));
    draw_catalog_text(std::to_string(entry.price),
                      text_x + MERCHANT_CATALOG_COIN_SIZE + MERCHANT_CATALOG_GAP, y, TITLE_COLOR);
}

std::string DialogueRenderer::catalog_label(const std::string& name) {
    std::string label = name;
    std::replace(label.begin(), label.end(), '_', ' ');
    if (!label.empty())
        label[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(label[0])));
    return label;
}

ItemTexture DialogueRenderer::catalog_icon(const CatalogEntryDTO& entry) const {
    if (entry.product == Protocol_constants::CATALOG_ITEM)
        return texture_manager.get_item_texture(entry.id, Protocol_constants::QUALITY_BASE);
    const bool cow = entry.id == Protocol_constants::ANIMAL_COW;
    const int* src = cow ? COW_ICON_SRC : CHICKEN_ICON_SRC;
    return ItemTexture{.texture = texture_manager.get_texture(cow ? PATH_COW : PATH_CHICKEN),
                       .source = SDL2pp::Rect(src[0], src[1], src[2], src[3]),
                       .has_source_rect = true};
}

int DialogueRenderer::draw_catalog_text(const std::string& text, int x, int y,
                                        SDL_Color color) const {
    SDL2pp::Texture texture(renderer, catalog_font.RenderText_Blended(text, color));
    const int text_y = y + (MERCHANT_CATALOG_ROW_HEIGHT - texture.GetHeight()) / 2;
    renderer.Copy(texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(x, text_y, texture.GetWidth(), texture.GetHeight()));
    return texture.GetWidth();
}

void DialogueRenderer::render_gift_offer_message(const GiftOffer& offer, auto draw_text) const {

    draw_text("Regalo", INFO_OFFER, MERCHANT_DIALOG_Y + 24, TITLE_COLOR);
    const std::string message =
            offer.message.empty() ? offer.giver_name + " te quiere regalar:" : offer.message;
    draw_text(message, INFO_OFFER, MERCHANT_DIALOG_Y + 65, TEXT_COLOR);

    const ItemTexture item =
            texture_manager.get_item_texture(offer.item.item_id, offer.item.quality);
    item.texture->SetColorMod(255, 255, 255);
    renderer.Copy(
            *item.texture,
            item.has_source_rect ? SDL2pp::Optional<SDL2pp::Rect>(item.source) : SDL2pp::NullOpt,
            SDL2pp::Rect(INFO_OFFER, MERCHANT_DIALOG_Y + 110, 48, 48));
    draw_text("Cantidad: " + std::to_string(offer.item.quantity), INFO_OFFER + 65,
              MERCHANT_DIALOG_Y + 125, TEXT_COLOR);
}

void DialogueRenderer::render_gift_offer_buttons(auto draw_text) const {
    renderer.SetDrawColor(74, 56, 61, 255);
    renderer.FillRect(SDL2pp::Rect(BUTTON_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT));
    renderer.FillRect(SDL2pp::Rect(BUTTON_X + BUTTON_WIDTH + BUTTON_GAP, BUTTON_Y, BUTTON_WIDTH,
                                   BUTTON_HEIGHT));
    draw_text(ACCEPT_GIFT_STR, BUTTON_X + 35, BUTTON_Y + 7, TEXT_COLOR);
    draw_text(REJECT_GIFT_STR, BUTTON_X + BUTTON_WIDTH + BUTTON_GAP + 25, BUTTON_Y + 7, TEXT_COLOR);
}

void DialogueRenderer::render_gift_offer(const GiftOffer& offer) const {
    render_background_chat();

    auto draw_text = [this](const std::string& text, int x, int y, SDL_Color color) {
        SDL2pp::Surface surface(TTF_RenderUTF8_Blended_Wrapped(
                font.Get(), text.c_str(), color,
                MERCHANT_DIALOG_WIDTH - 2 * MERCHANT_DIALOG_PADDING));
        SDL2pp::Texture texture(renderer, surface);
        renderer.Copy(texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
    };

    render_gift_offer_message(offer, draw_text);

    if (!offer.error_message.empty())
        draw_text(offer.error_message, INFO_OFFER, MERCHANT_DIALOG_Y + 190, TITLE_COLOR);

    render_gift_offer_buttons(draw_text);
}


void DialogueRenderer::render_menu_background() const {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(31, 24, 30, 235);
    renderer.FillRect(
            SDL2pp::Rect(MENU_DIALOG_X, MENU_DIALOG_Y, MENU_DIALOG_WIDTH, MENU_DIALOG_HEIGHT));
    renderer.SetDrawColor(236, 190, 96, 255);
    renderer.DrawRect(
            SDL2pp::Rect(MENU_DIALOG_X, MENU_DIALOG_Y, MENU_DIALOG_WIDTH, MENU_DIALOG_HEIGHT));
}

void DialogueRenderer::render_menu_options() const {
    const std::array<std::string, 5> options = {RETURN_GAME, CONFIGURATION, MAKE_MULTIPLAYER,
                                                BACK_TO_LOBBY, EXIT_GAME};
    for (size_t index = 0; index < options.size(); ++index) {
        const int option_y =
                MENU_OPTION_Y + static_cast<int>(index) * (MENU_OPTION_HEIGHT + MENU_OPTION_GAP);
        renderer.SetDrawColor(74, 56, 61, 255);
        renderer.FillRect(
                SDL2pp::Rect(MENU_OPTION_X, option_y, MENU_OPTION_WIDTH, MENU_OPTION_HEIGHT));
        SDL2pp::Texture option(renderer, font.RenderText_Blended(options[index], TEXT_COLOR));
        const int option_x = MENU_OPTION_X + (MENU_OPTION_WIDTH - option.GetWidth()) / 2;
        renderer.Copy(option, SDL2pp::NullOpt,
                      SDL2pp::Rect(option_x, option_y + 5, option.GetWidth(), option.GetHeight()));
    }
}

void DialogueRenderer::render_config_title() const {
    SDL2pp::Texture title(renderer, font.RenderText_Blended("Configuracion", TITLE_COLOR));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(MENU_DIALOG_X + (MENU_DIALOG_WIDTH - title.GetWidth()) / 2,
                               MENU_DIALOG_Y + PAUSE_PADDING, title.GetWidth(), title.GetHeight()));
}

void DialogueRenderer::render_config_plus_minus(int x, int y, const std::string& label) const {
    renderer.SetDrawColor(74, 56, 61, 255);
    renderer.FillRect(SDL2pp::Rect(x, y, SOUND_BUTTON_WIDTH, SOUND_BUTTON_HEIGHT));
    SDL2pp::Texture button(renderer, font.RenderText_Blended(label, TEXT_COLOR));
    renderer.Copy(button, SDL2pp::NullOpt,
                  SDL2pp::Rect(x + (SOUND_BUTTON_WIDTH - button.GetWidth()) / 2,
                               y + (SOUND_BUTTON_HEIGHT - button.GetHeight()) / 2,
                               button.GetWidth(), button.GetHeight()));
}

void DialogueRenderer::render_config_labels(auto draw_text) const {
    const SDL_Point resolution = video_settings.windowed_size();
    const std::array<std::string, 5> labels = {
            "Resolucion ventana: " + std::to_string(resolution.x) + " x " +
                    std::to_string(resolution.y),
            std::string("Pantalla: ") + (video_settings.fullscreen() ? "Completa" : "Ventana"),
            "General: " + std::to_string(sound_manager.get_master_volume()) + "%",
            "Efectos: " + std::to_string(sound_manager.get_effects_volume()) + "%",
            "Musica: " + std::to_string(sound_manager.get_music_volume()) + "%"};
    for (size_t row = 0; row < labels.size(); ++row) {
        const int y = SOUND_ROW_Y + static_cast<int>(row) * SOUND_ROW_GAP;
        draw_text(labels[row], SOUND_ROW_X, y + 9, TEXT_COLOR);
        for (const auto& [x, label]:
             {std::pair{SOUND_MINUS_X, "-"}, std::pair{SOUND_PLUS_X, "+"}}) {
            render_config_plus_minus(x, y, label);
        }
    }
}

void DialogueRenderer::render_config_escape() const {
    renderer.SetDrawColor(74, 56, 61, 255);
    renderer.FillRect(
            SDL2pp::Rect(MENU_OPTION_X, SOUND_BACK_Y, MENU_OPTION_WIDTH, MENU_OPTION_HEIGHT));
    SDL2pp::Texture back(renderer, font.RenderText_Blended("Volver", TEXT_COLOR));
    renderer.Copy(back, SDL2pp::NullOpt,
                  SDL2pp::Rect(MENU_OPTION_X + (MENU_OPTION_WIDTH - back.GetWidth()) / 2,
                               SOUND_BACK_Y + 5, back.GetWidth(), back.GetHeight()));
}

void DialogueRenderer::render_config_settings() const {
    auto draw_text = [this](const std::string& text, int x, int y, SDL_Color color) {
        SDL2pp::Texture texture(renderer, font.RenderText_Blended(text, color));
        renderer.Copy(texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
    };

    render_config_title();
    render_config_labels(draw_text);
    render_config_escape();
}

void DialogueRenderer::render_menu() const {
    render_menu_background();

    auto draw_centered_text = [this](const std::string& text, int y, SDL_Color color) {
        SDL2pp::Texture texture(renderer, font.RenderText_Blended(text, color));
        const int x = MENU_DIALOG_X + (MENU_DIALOG_WIDTH - texture.GetWidth()) / 2;
        renderer.Copy(texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
    };

    if (sound_settings_open) {
        render_config_settings();
        return;
    }

    render_menu_options();

    draw_centered_text(CONFIGURATION, PAUSE_POS_Y, TITLE_COLOR);

    const std::string code = game_state.get_multiplayer_code();
    if (!code.empty())
        draw_centered_text(MULTIPLAYER_CODE + code, MENU_DIALOG_Y + CODE_PADDING, TITLE_COLOR);
}

void DialogueRenderer::render() {
    const auto offer = game_state.get_gift_offer();
    if (offer)
        render_gift_offer(*offer);
    else
        render_merchant_dialog();
    if (menu_open)
        render_menu();
}
