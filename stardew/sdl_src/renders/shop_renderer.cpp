#include "shop_renderer.h"

#include <SDL2/SDL_ttf.h>

#include "../sdl_constants.h"

using namespace SDL_Constants;

ShopRenderer::ShopRenderer(SDL2pp::Renderer& renderer, GameState& game_state,
                           TextureManager& texture_manager):
        renderer(renderer),
        game_state(game_state),
        texture_manager(texture_manager),
        clock_font(CHAT_FONT_PATH, CLOCK_FONT_SIZE) {}

void ShopRenderer::render_background_chat() const {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(31, 24, 30, 235);
    renderer.FillRect(SDL2pp::Rect(MERCHANT_DIALOG_X, MERCHANT_DIALOG_Y, MERCHANT_DIALOG_WIDTH,
                                   MERCHANT_DIALOG_HEIGHT));
    renderer.SetDrawColor(236, 190, 96, 255);
    renderer.DrawRect(SDL2pp::Rect(MERCHANT_DIALOG_X, MERCHANT_DIALOG_Y, MERCHANT_DIALOG_WIDTH,
                                   MERCHANT_DIALOG_HEIGHT));
}

void ShopRenderer::render_npc_name_and_greeting(auto merchant) const {
    SDL2pp::Texture title(renderer, clock_font.RenderText_Blended(merchant->name, TITLE_COLOR));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING,
                               MERCHANT_DIALOG_Y + MERCHANT_DIALOG_PADDING, title.GetWidth(),
                               title.GetHeight()));

    SDL2pp::Texture greeting(renderer,
                             clock_font.RenderText_Blended(merchant->greeting, TEXT_COLOR));
    renderer.Copy(greeting, SDL2pp::NullOpt,
                  SDL2pp::Rect(MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING, MERCHANT_DIALOG_Y + 70,
                               greeting.GetWidth(), greeting.GetHeight()));
}
void ShopRenderer::render_escape_text() const {
    SDL2pp::Texture close_text(renderer,
                               clock_font.RenderText_Blended("ESC para cerrar", TEXT_COLOR));
    renderer.Copy(close_text, SDL2pp::NullOpt,
                  SDL2pp::Rect(MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING,
                               MERCHANT_DIALOG_Y + MERCHANT_DIALOG_HEIGHT - 45,
                               close_text.GetWidth(), close_text.GetHeight()));
}

void ShopRenderer::render_merchant_commands(std::optional<MerchantDialog> merchant) const {
    for (size_t index = 0; index < merchant->commands.size(); ++index) {
        const int command_y = MERCHANT_DIALOG_COMMAND_Y +
                              static_cast<int>(index) * (MERCHANT_DIALOG_COMMAND_HEIGHT +
                                                         MERCHANT_DIALOG_COMMAND_GAP);
        renderer.SetDrawColor(74, 56, 61, 255);
        renderer.FillRect(SDL2pp::Rect(MERCHANT_DIALOG_COMMAND_X, command_y,
                                       MERCHANT_DIALOG_COMMAND_WIDTH,
                                       MERCHANT_DIALOG_COMMAND_HEIGHT));
        SDL2pp::Texture command(
                renderer, clock_font.RenderText_Blended(merchant->commands[index], TEXT_COLOR));
        renderer.Copy(command, SDL2pp::NullOpt,
                      SDL2pp::Rect(MERCHANT_DIALOG_COMMAND_X + MERCHANT_DIALOG_PADDING,
                                   command_y + 5, command.GetWidth(), command.GetHeight()));
    }
}

void ShopRenderer::render_merchant_dialog() const {
    const auto merchant = game_state.get_merchant_dialog();
    if (!merchant)
        return;

    render_background_chat();
    render_npc_name_and_greeting(merchant);
    render_merchant_commands(merchant);
    render_escape_text();
}


void ShopRenderer::render_gift_offer(const GiftOffer& offer) const {
    render_background_chat();

    auto draw_text = [this](const std::string& text, int x, int y, SDL_Color color) {
        SDL2pp::Surface surface(TTF_RenderUTF8_Blended_Wrapped(
                clock_font.Get(), text.c_str(), color,
                MERCHANT_DIALOG_WIDTH - 2 * MERCHANT_DIALOG_PADDING));
        SDL2pp::Texture texture(renderer, surface);
        renderer.Copy(texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
    };

    const int left = MERCHANT_DIALOG_X + MERCHANT_DIALOG_PADDING;
    draw_text("Regalo", left, MERCHANT_DIALOG_Y + 24, TITLE_COLOR);
    const std::string message =
            offer.message.empty() ? offer.giver_name + " te quiere regalar:" : offer.message;
    draw_text(message, left, MERCHANT_DIALOG_Y + 65, TEXT_COLOR);

    const ItemTexture item =
            texture_manager.get_item_texture(offer.item.item_id, offer.item.quality);
    item.texture->SetColorMod(255, 255, 255);
    renderer.Copy(
            *item.texture,
            item.has_source_rect ? SDL2pp::Optional<SDL2pp::Rect>(item.source) : SDL2pp::NullOpt,
            SDL2pp::Rect(left, MERCHANT_DIALOG_Y + 110, 48, 48));
    draw_text("Cantidad: " + std::to_string(offer.item.quantity), left + 65,
              MERCHANT_DIALOG_Y + 125, TEXT_COLOR);

    if (!offer.error_message.empty())
        draw_text(offer.error_message, left, MERCHANT_DIALOG_Y + 190, TITLE_COLOR);

    const int button_y = MERCHANT_DIALOG_Y + 260;
    const int button_width = 220;
    const int button_height = MERCHANT_DIALOG_COMMAND_HEIGHT;
    const int button_gap = 20;
    const int button_x =
            MERCHANT_DIALOG_X + (MERCHANT_DIALOG_WIDTH - 2 * button_width - button_gap) / 2;
    renderer.SetDrawColor(74, 56, 61, 255);
    renderer.FillRect(SDL2pp::Rect(button_x, button_y, button_width, button_height));
    renderer.FillRect(SDL2pp::Rect(button_x + button_width + button_gap, button_y, button_width,
                                   button_height));
    draw_text("[Y] Aceptar", button_x + 35, button_y + 7, TEXT_COLOR);
    draw_text("[N] Rechazar", button_x + button_width + button_gap + 25, button_y + 7, TEXT_COLOR);
}

void ShopRenderer::render() {
    const auto offer = game_state.get_gift_offer();
    if (offer)
        render_gift_offer(*offer);
    else
        render_merchant_dialog();
}
