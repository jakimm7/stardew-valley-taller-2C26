#include "dialogue_renderer.h"

#include <array>
#include <utility>

#include <SDL2/SDL_ttf.h>

#include "../sdl_constants.h"

using namespace SDL_Constants;

DialogueRenderer::DialogueRenderer(SDL2pp::Renderer& renderer, GameState& game_state,
                                   TextureManager& texture_manager, SoundManager& sound_manager,
                                   bool& menu_open, bool& sound_settings_open):
        renderer(renderer),
        game_state(game_state),
        texture_manager(texture_manager),
        sound_manager(sound_manager),
        clock_font(CHAT_FONT_PATH, CLOCK_FONT_SIZE),
        menu_open(menu_open),
        sound_settings_open(sound_settings_open) {}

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
void DialogueRenderer::render_escape_text() const {
    SDL2pp::Texture close_text(renderer,
                               clock_font.RenderText_Blended("ESC para cerrar", TEXT_COLOR));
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
        SDL2pp::Texture command(
                renderer, clock_font.RenderText_Blended(merchant->commands[index], TEXT_COLOR));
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
}


void DialogueRenderer::render_gift_offer(const GiftOffer& offer) const {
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
    const std::array<std::string, 5> options = {RETURN_GAME, MAKE_MULTIPLAYER, SOUND_SETTINGS,
                                                BACK_TO_LOBBY, EXIT_GAME};
    for (size_t index = 0; index < options.size(); ++index) {
        const int option_y =
                MENU_OPTION_Y + static_cast<int>(index) * (MENU_OPTION_HEIGHT + MENU_OPTION_GAP);
        renderer.SetDrawColor(74, 56, 61, 255);
        renderer.FillRect(
                SDL2pp::Rect(MENU_OPTION_X, option_y, MENU_OPTION_WIDTH, MENU_OPTION_HEIGHT));
        SDL2pp::Font font(CHAT_FONT_PATH, CLOCK_FONT_SIZE);
        SDL2pp::Texture option(renderer, font.RenderText_Blended(options[index], TEXT_COLOR));
        const int option_x = MENU_OPTION_X + (MENU_OPTION_WIDTH - option.GetWidth()) / 2;
        renderer.Copy(option, SDL2pp::NullOpt,
                      SDL2pp::Rect(option_x, option_y + 5, option.GetWidth(), option.GetHeight()));
    }
}

void DialogueRenderer::render_sound_settings() const {
    auto draw_text = [this](const std::string& text, int x, int y, SDL_Color color) {
        SDL2pp::Texture texture(renderer, clock_font.RenderText_Blended(text, color));
        renderer.Copy(texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
    };

    SDL2pp::Texture title(renderer, clock_font.RenderText_Blended("Sonido", TITLE_COLOR));
    renderer.Copy(title, SDL2pp::NullOpt,
                  SDL2pp::Rect(MENU_DIALOG_X + (MENU_DIALOG_WIDTH - title.GetWidth()) / 2,
                               MENU_DIALOG_Y + PAUSE_PADDING, title.GetWidth(), title.GetHeight()));

    const std::array<std::string, 3> labels = {"General", "Efectos", "Musica"};
    const std::array<int, 3> values = {sound_manager.get_master_volume(),
                                       sound_manager.get_effects_volume(),
                                       sound_manager.get_music_volume()};
    for (size_t row = 0; row < labels.size(); ++row) {
        const int y = SOUND_ROW_Y + static_cast<int>(row) * SOUND_ROW_GAP;
        draw_text(labels[row] + ": " + std::to_string(values[row]) + "%", SOUND_ROW_X, y + 9,
                  TEXT_COLOR);
        for (const auto& [x, label]:
             {std::pair{SOUND_MINUS_X, "-"}, std::pair{SOUND_PLUS_X, "+"}}) {
            renderer.SetDrawColor(74, 56, 61, 255);
            renderer.FillRect(SDL2pp::Rect(x, y, SOUND_BUTTON_WIDTH, SOUND_BUTTON_HEIGHT));
            SDL2pp::Texture button(renderer, clock_font.RenderText_Blended(label, TEXT_COLOR));
            renderer.Copy(button, SDL2pp::NullOpt,
                          SDL2pp::Rect(x + (SOUND_BUTTON_WIDTH - button.GetWidth()) / 2,
                                       y + (SOUND_BUTTON_HEIGHT - button.GetHeight()) / 2,
                                       button.GetWidth(), button.GetHeight()));
        }
    }

    const int back_y = SOUND_BACK_Y;
    renderer.SetDrawColor(74, 56, 61, 255);
    renderer.FillRect(SDL2pp::Rect(MENU_OPTION_X, back_y, MENU_OPTION_WIDTH, MENU_OPTION_HEIGHT));
    SDL2pp::Texture back(renderer, clock_font.RenderText_Blended("Volver", TEXT_COLOR));
    renderer.Copy(back, SDL2pp::NullOpt,
                  SDL2pp::Rect(MENU_OPTION_X + (MENU_OPTION_WIDTH - back.GetWidth()) / 2,
                               back_y + 5, back.GetWidth(), back.GetHeight()));
}

void DialogueRenderer::render_menu() const {
    render_menu_background();

    auto draw_centered_text = [this](const std::string& text, int y, int size, SDL_Color color) {
        SDL2pp::Font font(CHAT_FONT_PATH, size);
        SDL2pp::Texture texture(renderer, font.RenderText_Blended(text, color));
        const int x = MENU_DIALOG_X + (MENU_DIALOG_WIDTH - texture.GetWidth()) / 2;
        renderer.Copy(texture, SDL2pp::NullOpt,
                      SDL2pp::Rect(x, y, texture.GetWidth(), texture.GetHeight()));
    };

    if (sound_settings_open) {
        render_sound_settings();
        return;
    }

    render_menu_options();

    draw_centered_text(PAUSE, PAUSE_POS_Y, PAUSE_SIZE, TITLE_COLOR);

    const std::string code = game_state.get_multiplayer_code();
    if (!code.empty())
        draw_centered_text(MULTIPLAYER_CODE + code, MENU_DIALOG_Y + CODE_PADDING, CLOCK_FONT_SIZE,
                           TITLE_COLOR);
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
