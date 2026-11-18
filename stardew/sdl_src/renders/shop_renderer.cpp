#include "shop_renderer.h"

#include "../sdl_constants.h"

using namespace SDL_Constants;

ShopRenderer::ShopRenderer(SDL2pp::Renderer& renderer, GameState& game_state):
        renderer(renderer), game_state(game_state), clock_font(CHAT_FONT_PATH, CLOCK_FONT_SIZE) {}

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


void ShopRenderer::render() { render_merchant_dialog(); }
