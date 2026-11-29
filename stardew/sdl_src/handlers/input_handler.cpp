#include "input_handler.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <optional>
#include <string>
#include <unordered_map>

#include <SDL2/SDL_image.h>  // Si no lo pongo no me corre las flags
#include <SDL2pp/SDL2pp.hh>

#include "../../client_src/chat/chat_parser.h"
#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

InputHandler::InputHandler(int id, Queue<OperationDTO>& outgoing, std::atomic<bool>& running_flag,
                           GameState& state, const WorldMap& map, SoundManager& audio,
                           VideoSettings& video, bool& menu_open_flag,
                           bool& sound_settings_open_flag, bool& chest_open_flag,
                           bool& return_to_lobby_flag):
        my_id(id),
        outgoing(outgoing),
        is_running(running_flag),
        game_state(state),
        world_map(map),
        sound_manager(audio),
        video_settings(video),
        menu_open(menu_open_flag),
        sound_settings_open(sound_settings_open_flag),
        chest_open(chest_open_flag),
        return_to_lobby(return_to_lobby_flag) {
    // SDL arranca con el ingreso de texto activado: lo apagamos hasta que se abra el chat,
    // asi las teclas no generan SDL_TEXTINPUT que handle_keydown leeria como teclas.
    SDL_StopTextInput();
}

void InputHandler::open_chat(const std::string& initial_text) {
    writing_chat = true;
    chat_text = initial_text;
    game_state.set_chat_draft(chat_text);
    SDL_StartTextInput();
}

void InputHandler::close_chat() {
    chat_text.clear();
    writing_chat = false;
    game_state.set_chat_draft(std::nullopt);
    SDL_StopTextInput();
}

void InputHandler::send_chat_message() {
    if (chat_text.empty()) {
        close_chat();  // Enter con el chat vacio lo cierra
        return;
    }

    const auto merchant = game_state.get_merchant_dialog();
    const auto operation = ChatParser::parse(
            chat_text, merchant ? std::optional<uint16_t>(merchant->id) : std::nullopt);
    if (operation)
        outgoing.push(*operation);
    close_chat();
}

void InputHandler::handle_chat_typing(const SDL_Event& event) {
    if (event.type == SDL_TEXTINPUT) {
        chat_text += event.text.text;
        game_state.set_chat_draft(chat_text);
        return;
    }

    if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_RETURN) {
            send_chat_message();
        } else if (event.key.keysym.sym == SDLK_ESCAPE) {
            close_chat();
        } else if (event.key.keysym.sym == SDLK_BACKSPACE && !chat_text.empty()) {
            chat_text.pop_back();
            game_state.set_chat_draft(chat_text);
        }
    }
}

// Pide levantar el drop mas cercano; el servidor valida que estes en rango.
void InputHandler::pick_up_nearest_loot() {
    const auto& entities = game_state.get_entities();
    auto me = entities.find(my_id);
    if (me == entities.end())
        return;

    const LootDTO* nearest = nullptr;
    long best_distance = 0;
    const std::vector<LootDTO> loot = game_state.get_loot();
    for (const LootDTO& drop: loot) {
        const int item_y = drop.pos_y + MapConstants::TILE_SIZE / 2;
        const int body_y = std::clamp(
                item_y, me->second.y + MapConstants::TILE_SIZE / 2,
                me->second.y + MapConstants::PLAYER_HEIGHT - MapConstants::TILE_SIZE / 2);
        const long dx = (drop.pos_x + MapConstants::TILE_SIZE / 2) -
                        (me->second.x + MapConstants::PLAYER_WIDTH / 2);
        const long dy = item_y - body_y;
        const long distance = dx * dx + dy * dy;  // al cuadrado: alcanza para comparar
        if (nearest == nullptr || distance < best_distance) {
            nearest = &drop;
            best_distance = distance;
        }
    }
    if (nearest == nullptr)
        return;  // no hay nada en el piso de esta zona
    outgoing.push(OperationDTO{.domain = INTERACT, .action = LOOT, .target_id = nearest->loot_id});
}

void InputHandler::handle_keydown(const SDL_Event& event) {
    static const std::unordered_map<SDL_Keycode, OperationDTO> key_bindings = {
            {SDLK_q, OperationDTO{.domain = INTERACT, .action = BED}},
    };

    const auto offer = game_state.get_gift_offer();
    if (game_state.is_endgame_open()) {
        if (event.type == SDL_KEYDOWN &&
            (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_c))
            game_state.close_endgame();
        else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_DOWN)
            game_state.scroll_endgame(60);
        else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_UP)
            game_state.scroll_endgame(-60);
        return;
    }
    if (!writing_chat && !menu_open && !chest_open && event.type == SDL_KEYDOWN) {
        const auto merchant = game_state.get_merchant_dialog();
        if (merchant && merchant->catalog && event.key.keysym.sym == SDLK_DOWN) {
            game_state.scroll_merchant_catalog(60);
            return;
        }
        if (merchant && merchant->catalog && event.key.keysym.sym == SDLK_UP) {
            game_state.scroll_merchant_catalog(-60);
            return;
        }
    }
    if (event.type == SDL_KEYDOWN && event.key.repeat == 0 && offer && !is_unconscious() &&
        (event.key.keysym.sym == SDLK_s || event.key.keysym.sym == SDLK_n)) {
        outgoing.push(OperationDTO{
                .domain = INTERACT,
                .action = PLAYER,
                .sub_action = event.key.keysym.sym == SDLK_s ? GIFT_ACCEPT : GIFT_REJECT,
                .target_id = offer->giver_id});
        return;
    }

    if (event.type == SDL_KEYDOWN && event.key.repeat == 0)
        press_movement_key(event.key.keysym.sym);

    if (writing_chat) {
        handle_chat_typing(event);
        return;
    }

    if (menu_open) {
        if (event.key.keysym.sym == SDLK_ESCAPE) {
            if (sound_settings_open) {
                sound_settings_open = false;
                return;
            }
            menu_open = false;
            game_state.close_menu();
            game_state.clear_menu_open_flag();
            outgoing.push(OperationDTO{.domain = SETTINGS, .action = RESUME_GAME});
        }
        return;
    }

    if (chest_open) {
        if (event.key.keysym.sym == SDLK_ESCAPE) {
            chest_open = false;
            game_state.close_chest();
        }
        return;
    }

    if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE &&
        game_state.is_bundles_panel_open()) {
        game_state.close_bundles_panel();
        return;
    }

    if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE &&
        game_state.get_merchant_dialog()) {
        game_state.close_merchant();
        return;
    }

    if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE &&
        game_state.get_selected_furniture()) {
        game_state.set_selected_furniture(std::nullopt);
        return;
    }

    if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
        menu_open = true;
        sound_settings_open = false;
        game_state.set_menu_open_flag();
        outgoing.push(OperationDTO{.domain = SETTINGS, .action = PAUSE_GAME});
        return;
    }

    if (event.key.keysym.sym == SDLK_RETURN) {
        open_chat("");
        return;
    }

    if (is_unconscious())
        return;

    // Logica para seleccionar un slot del inventario con las teclas 1-9
    if (event.key.keysym.sym >= SDLK_1 && event.key.keysym.sym <= SDLK_9) {
        game_state.set_selected_inventory_slot(static_cast<size_t>(event.key.keysym.sym - SDLK_1));
        return;
    }

    // Logica para levantar el item del piso mas cercano con la tecla E
    if (event.key.keysym.sym == SDLK_e) {
        pick_up_nearest_loot();
        return;
    }

    if (event.key.keysym.sym == SDLK_c) {
        if (game_state.is_bundles_panel_open())
            game_state.close_bundles_panel();
        else
            outgoing.push(OperationDTO{
                    .domain = INTERACT, .action = COMMUNITY_CENTER, .sub_action = CC_STATUS});
        return;
    }
    if (event.key.keysym.sym == SDLK_f) {
        const size_t selected_slot = game_state.get_selected_inventory_slot();
        if (selected_slot < INVENTORY_SLOT_COUNT) {
            outgoing.push(OperationDTO{.domain = INTERACT,
                                       .action = COMMUNITY_CENTER,
                                       .sub_action = CC_DONATE_ITEM,
                                       .target_id = static_cast<uint16_t>(selected_slot)});
        }
        return;
    }
    if (event.key.keysym.sym == SDLK_r) {
        outgoing.push(OperationDTO{
                .domain = INTERACT, .action = COMMUNITY_CENTER, .sub_action = CC_CLAIM});
        return;
    }
    if (event.key.keysym.sym == SDLK_i) {
        outgoing.push(OperationDTO{
                .domain = INTERACT, .action = COMMUNITY_CENTER, .sub_action = CC_START_COMBAT});
        return;
    }
    if (event.key.keysym.sym == SDLK_g) {
        outgoing.push(OperationDTO{
                .domain = INTERACT, .action = COMMUNITY_CENTER, .sub_action = CC_DONATE_GOLD});
        return;
    }

    // Logica para usar el item seleccionado del inventario con la tecla espacio
    if (event.key.keysym.sym == SDLK_SPACE) {
        const size_t selected_slot = game_state.get_selected_inventory_slot();
        if (selected_slot < INVENTORY_SLOT_COUNT) {
            outgoing.push(OperationDTO{.domain = INTERACT,
                                       .action = INVENTORY,
                                       .sub_action = OBJECT,
                                       .target_id = static_cast<uint16_t>(selected_slot)});
        }
        return;
    }

    auto it = key_bindings.find(event.key.keysym.sym);
    if (it == key_bindings.end())
        return;

    outgoing.push(it->second);
}

std::optional<uint8_t> InputHandler::movement_direction(SDL_Keycode key) {
    static const std::unordered_map<SDL_Keycode, uint8_t> movement_keys = {
            {SDLK_d, RIGHT}, {SDLK_RIGHT, RIGHT}, {SDLK_a, LEFT}, {SDLK_LEFT, LEFT},
            {SDLK_w, UP},    {SDLK_UP, UP},       {SDLK_s, DOWN}, {SDLK_DOWN, DOWN},
    };
    auto it = movement_keys.find(key);
    if (it == movement_keys.end())
        return std::nullopt;
    return it->second;
}

void InputHandler::press_movement_key(SDL_Keycode key) {
    if (!movement_direction(key))
        return;
    if (std::find(held_movement_keys.begin(), held_movement_keys.end(), key) ==
        held_movement_keys.end())
        held_movement_keys.push_back(key);
}

void InputHandler::release_movement_key(SDL_Keycode key) {
    held_movement_keys.erase(std::remove(held_movement_keys.begin(), held_movement_keys.end(), key),
                             held_movement_keys.end());
}

bool InputHandler::is_movement_blocked() const {
    return writing_chat || menu_open || chest_open ||
           game_state.get_merchant_dialog().has_value() || game_state.is_bundles_panel_open() ||
           game_state.is_endgame_open() || is_unconscious();
}

bool InputHandler::is_unconscious() const { return game_state.is_unconscious(my_id); }

void InputHandler::sync_movement() {
    uint8_t wanted = STOP;
    if (!held_movement_keys.empty() && !is_movement_blocked())
        wanted = *movement_direction(held_movement_keys.back());
    if (wanted == sent_movement)
        return;
    sent_movement = wanted;
    outgoing.push(OperationDTO{.domain = MOVEMENT, .action = wanted});
}

std::optional<size_t> InputHandler::merchant_command_at(const MerchantDialog& merchant, int x,
                                                        int y) const {
    for (size_t index = 0; index < merchant.commands.size(); ++index) {
        const int command_y = MERCHANT_DIALOG_COMMAND_Y +
                              static_cast<int>(index) * (MERCHANT_DIALOG_COMMAND_HEIGHT +
                                                         MERCHANT_DIALOG_COMMAND_GAP);
        if (x >= MERCHANT_DIALOG_COMMAND_X &&
            x <= MERCHANT_DIALOG_COMMAND_X + MERCHANT_DIALOG_COMMAND_WIDTH && y >= command_y &&
            y <= command_y + MERCHANT_DIALOG_COMMAND_HEIGHT)
            return index;
    }
    return std::nullopt;
}

std::optional<CatalogHitbox> InputHandler::catalog_entry_at(const MerchantDialog& merchant, int x,
                                                            int y) const {
    const SDL2pp::Point point(x, y);
    for (const CatalogHitbox& hitbox: merchant.catalog_hitboxes) {
        if (hitbox.area.Contains(point))
            return hitbox;
    }
    return std::nullopt;
}

void InputHandler::handle_clicking_npc(const SDL_Event& event) {
    const auto merchant = game_state.get_merchant_dialog();
    if (!merchant)
        return;

    if (const auto index = merchant_command_at(*merchant, event.button.x, event.button.y)) {
        const std::string& command = merchant->commands[*index];
        // Si el comando tiene parametros ("/comprar <producto> <cantidad>"), se abre el
        // chat con el comando escrito para que el jugador complete el resto.
        const size_t first_param = command.find('<');
        if (first_param != std::string::npos) {
            open_chat(command.substr(0, first_param));
            return;
        }
        const auto operation = ChatParser::parse(command, merchant->id);
        if (operation)
            outgoing.push(*operation);
        return;
    }

    if (const auto hitbox = catalog_entry_at(*merchant, event.button.x, event.button.y)) {
        const std::string verb =
                hitbox->entry.trade == CATALOG_SELLS ? CATALOG_BUY_COMMAND : CATALOG_SELL_COMMAND;
        const std::string command = verb + " " + hitbox->entry.name + " ";
        open_chat(command + std::to_string(next_catalog_quantity(command)));
    }
}

int InputHandler::next_catalog_quantity(const std::string& command) const {
    if (!writing_chat || !chat_text.starts_with(command))
        return 1;
    const std::string amount = chat_text.substr(command.size());
    int quantity = 0;
    const auto [end, error] =
            std::from_chars(amount.data(), amount.data() + amount.size(), quantity);
    if (amount.empty() || error != std::errc() || end != amount.data() + amount.size())
        return 1;
    return quantity + 1;
}

void InputHandler::click_option_menu(int option) {
    if (option == 0) {
        menu_open = false;
        game_state.close_menu();
        outgoing.push(OperationDTO{.domain = SETTINGS, .action = RESUME_GAME});
    } else if (option == 2) {
        outgoing.push(OperationDTO{.domain = SETTINGS, .action = MULTIPLAYER});
    } else if (option == 3) {
        game_state.close_menu();
        outgoing.push(OperationDTO{.domain = SETTINGS, .action = RESUME_GAME});
        return_to_lobby = true;
        is_running = false;
    } else if (option == 4) {
        sound_settings_open = false;
        game_state.close_menu();
        outgoing.push(OperationDTO{.domain = SETTINGS, .action = RESUME_GAME});
        is_running = false;
    } else {
        sound_settings_open = true;
    }
}

std::optional<int> InputHandler::menu_option_at(int x, int y) const {
    for (int option = 0; option < 5; ++option) {
        const int option_y = MENU_OPTION_Y + option * (MENU_OPTION_HEIGHT + MENU_OPTION_GAP);
        if (x >= MENU_OPTION_X && x <= MENU_OPTION_X + MENU_OPTION_WIDTH && y >= option_y &&
            y <= option_y + MENU_OPTION_HEIGHT)
            return option;
    }
    return std::nullopt;
}

bool InputHandler::is_sound_back_at(int x, int y) const {
    return x >= MENU_OPTION_X && x <= MENU_OPTION_X + MENU_OPTION_WIDTH && y >= SOUND_BACK_Y &&
           y <= SOUND_BACK_Y + MENU_OPTION_HEIGHT;
}

std::optional<std::pair<int, int>> InputHandler::sound_button_at(int x, int y) const {
    for (int row = 0; row < 5; ++row) {
        const int row_y = SOUND_ROW_Y + row * SOUND_ROW_GAP;
        if (y < row_y || y > row_y + SOUND_BUTTON_HEIGHT)
            continue;
        if (x >= SOUND_MINUS_X && x <= SOUND_MINUS_X + SOUND_BUTTON_WIDTH)
            return std::make_pair(row, -5);
        if (x >= SOUND_PLUS_X && x <= SOUND_PLUS_X + SOUND_BUTTON_WIDTH)
            return std::make_pair(row, 5);
    }
    return std::nullopt;
}

bool InputHandler::is_menu_button_at(int x, int y) const {
    if (sound_settings_open)
        return is_sound_back_at(x, y) || sound_button_at(x, y).has_value();
    return menu_option_at(x, y).has_value();
}

void InputHandler::adjust_sound_setting(int row, int change) {
    if (row == 0)
        video_settings.adjust_resolution(change);
    else if (row == 1)
        video_settings.set_fullscreen(change > 0);
    else if (row == 2)
        sound_manager.adjust_master_volume(change);
    else if (row == 3)
        sound_manager.adjust_effects_volume(change);
    else
        sound_manager.adjust_music_volume(change);
}

void InputHandler::handle_clicking_menu(const SDL_Event& event) {
    const int x = event.button.x;
    const int y = event.button.y;
    if (sound_settings_open) {
        if (is_sound_back_at(x, y)) {
            sound_settings_open = false;
            return;
        }
        if (const auto button = sound_button_at(x, y))
            adjust_sound_setting(button->first, button->second);
        return;
    }

    if (const auto option = menu_option_at(x, y))
        click_option_menu(*option);
}

bool InputHandler::is_chest_in_reach(const EntityRender& chest, const EntityRender& player,
                                     int world_x, int world_y) {
    const bool pointed = world_x >= chest.x && world_x <= chest.x + MapConstants::TILE_SIZE &&
                         world_y >= chest.y && world_y <= chest.y + MapConstants::TILE_SIZE;
    const double distance = std::hypot(static_cast<double>(player.x - chest.x),
                                       static_cast<double>(player.y - chest.y));
    return pointed && distance <= 48.0;
}

bool InputHandler::is_over_character(const EntityRender& entity, int world_x, int world_y) {
    return world_x >= entity.x && world_x <= entity.x + SPRITE_DRAW_WIDTH && world_y >= entity.y &&
           world_y <= entity.y + SPRITE_DRAW_HEIGHT;
}

bool InputHandler::is_entity_clickable(const EntityRender& entity, const EntityRender& player,
                                       int world_x, int world_y) const {
    if (entity.type == ENTITY_TYPE_CHEST)
        return is_chest_in_reach(entity, player, world_x, world_y);
    if (entity.type == ENTITY_TYPE_PLAYER && entity.id != my_id)
        return is_over_character(entity, world_x, world_y);
    if (entity.type == ENTITY_TYPE_NPC)
        return is_over_character(entity, world_x, world_y);
    if (entity.type == ENTITY_TYPE_WARP)
        return world_x >= entity.x && world_x < entity.x + MapConstants::TILE_SIZE &&
               world_y >= entity.y && world_y < entity.y + MapConstants::TILE_SIZE;
    return false;
}

void InputHandler::handle_clicking_chest(int world_x, int world_y, const EntityRender& entity,
                                         const EntityRender& player) {
    if (!is_chest_in_reach(entity, player, world_x, world_y))
        return;
    chest_open = true;
    game_state.open_chest(static_cast<uint16_t>(entity.id), {});
    outgoing.push(OperationDTO{.domain = INTERACT,
                               .action = CHEST,
                               .sub_action = CHEST_OPEN,
                               .sub_target_id = static_cast<uint16_t>(entity.id)});
}

std::optional<size_t> InputHandler::inventory_slot_from_chest_at(int x, int y) const {
    const int inventory_x = POS_X_INVENTORY_BAR + INVENTORY_PADDING_X - 15;
    if (x < inventory_x || x >= inventory_x + static_cast<int>(INVENTORY_SLOT_COUNT) * SLOT_SIZE ||
        y < SLOT_Y || y >= SLOT_Y + SLOT_SIZE)
        return std::nullopt;
    return static_cast<size_t>((x - inventory_x) / SLOT_SIZE);
}

std::optional<size_t> InputHandler::chest_slot_at(int x, int y) const {
    if (x < CHEST_SLOT_X ||
        x >= CHEST_SLOT_X + static_cast<int>(CHEST_COLUMNS) * CHEST_SLOT_STEP_X ||
        y < CHEST_SLOT_Y ||
        y >= CHEST_SLOT_Y + static_cast<int>(CHEST_SLOT_COUNT / CHEST_COLUMNS) * CHEST_SLOT_STEP_Y)
        return std::nullopt;
    const size_t column = static_cast<size_t>((x - CHEST_SLOT_X) / CHEST_SLOT_STEP_X);
    const size_t row = static_cast<size_t>((y - CHEST_SLOT_Y) / CHEST_SLOT_STEP_Y);
    return row * CHEST_COLUMNS + column;
}

void InputHandler::handle_clicking_inventory_chest(const SDL_Event& event) {
    if (const auto slot = inventory_slot_from_chest_at(event.button.x, event.button.y)) {
        outgoing.push(OperationDTO{.domain = INTERACT,
                                   .action = CHEST,
                                   .sub_action = CHEST_STORE,
                                   .target_id = static_cast<uint16_t>(*slot),
                                   .sub_target_id = game_state.get_open_chest_id()});
        return;
    }
    if (const auto slot = chest_slot_at(event.button.x, event.button.y))
        outgoing.push(OperationDTO{.domain = INTERACT,
                                   .action = CHEST,
                                   .sub_action = CHEST_TAKE,
                                   .target_id = static_cast<uint16_t>(*slot),
                                   .sub_target_id = game_state.get_open_chest_id()});
}

void InputHandler::handle_mouse_click(const SDL_Event& event) {
    game_state.set_click_flag();

    if (menu_open) {
        handle_clicking_menu(event);
        return;
    }

    if (chest_open) {
        handle_clicking_inventory_chest(event);
        return;
    }

    if (is_unconscious())
        return;

    handle_clicking_npc(event);

    const auto& entities = game_state.get_entities();
    const auto player = entities.find(my_id);
    if (player == entities.end())
        return;

    const auto [world_x, world_y] = to_world(player->second, event.button.x, event.button.y);

    if (const std::optional<int> selected = game_state.get_selected_furniture()) {
        auto furniture = entities.find(*selected);
        if (furniture != entities.end())
            move_selected_furniture(furniture->second, world_x, world_y);
        game_state.set_selected_furniture(std::nullopt);
        return;
    }

    for (const auto& [render_id, entity]: entities) {
        if (entity.type == ENTITY_TYPE_CHEST) {
            handle_clicking_chest(world_x, world_y, entity, player->second);
            continue;
        }
        if (!is_entity_clickable(entity, player->second, world_x, world_y))
            continue;
        if (entity.type == ENTITY_TYPE_PLAYER) {
            outgoing.push(OperationDTO{.domain = INTERACT,
                                       .action = PLAYER,
                                       .sub_action = GIFT_OFFER,
                                       .target_id = static_cast<uint16_t>(entity.id),
                                       .sub_target_id = static_cast<uint16_t>(
                                               game_state.get_selected_inventory_slot())});
            return;
        }
        const uint8_t action = entity.type == ENTITY_TYPE_WARP ? WARP : MERCHANT;
        outgoing.push(OperationDTO{.domain = INTERACT,
                                   .action = action,
                                   .target_id = static_cast<uint16_t>(entity.id)});
        return;
    }
    if (chest_open)
        return;

    if (const std::optional<int> furniture = furniture_at(entities, world_x, world_y, true)) {
        game_state.set_selected_furniture(furniture);
        game_state.add_chat_message("Hace click donde lo queres mover (Esc cancela)");
        return;
    }
    place_selected_furniture_item(world_x, world_y);
}

bool InputHandler::is_world_clickable_at(int x, int y) const {
    const auto& entities = game_state.get_entities();
    const auto player = entities.find(my_id);
    if (player == entities.end())
        return false;
    const auto [world_x, world_y] = to_world(player->second, x, y);
    for (const auto& [render_id, entity]: entities) {
        if (is_entity_clickable(entity, player->second, world_x, world_y))
            return true;
    }
    return furniture_at(entities, world_x, world_y, true).has_value();
}

bool InputHandler::is_pointing_at_clickable() const {
    if (menu_open)
        return is_menu_button_at(mouse_x, mouse_y);
    if (chest_open)
        return inventory_slot_from_chest_at(mouse_x, mouse_y).has_value() ||
               chest_slot_at(mouse_x, mouse_y).has_value();
    if (game_state.is_endgame_open() || is_unconscious())
        return false;
    if (const auto merchant = game_state.get_merchant_dialog()) {
        if (merchant_command_at(*merchant, mouse_x, mouse_y) ||
            catalog_entry_at(*merchant, mouse_x, mouse_y))
            return true;
    }
    return is_world_clickable_at(mouse_x, mouse_y);
}

void InputHandler::handle_right_click(const SDL_Event& event) {
    if (menu_open || chest_open || is_unconscious())
        return;
    if (game_state.get_selected_furniture()) {
        game_state.set_selected_furniture(std::nullopt);
        return;
    }
    const auto& entities = game_state.get_entities();
    const auto player = entities.find(my_id);
    if (player == entities.end())
        return;
    const auto [world_x, world_y] = to_world(player->second, event.button.x, event.button.y);
    const std::optional<int> furniture = furniture_at(entities, world_x, world_y, false);
    if (!furniture)
        return;
    outgoing.push(OperationDTO{.domain = INTERACT,
                               .action = DECORATION,
                               .sub_action = DECORATION_PICK_UP,
                               .target_id = static_cast<uint16_t>(entities.at(*furniture).id)});
}

bool InputHandler::handle_world_map_key(const SDL_Event& event) {
    if (writing_chat || event.type != SDL_KEYDOWN)
        return false;
    const SDL_Keycode key = event.key.keysym.sym;
    if (game_state.is_world_map_open()) {
        if (key == SDLK_m || key == SDLK_ESCAPE) {
            game_state.close_world_map();
            outgoing.push(OperationDTO{.domain = MAP, .action = CLOSE_WORLD_MAP});
        }
        return true;
    }
    if (key == SDLK_m && event.key.repeat == 0) {
        held_movement_keys.clear();
        game_state.toggle_world_map();
        outgoing.push(OperationDTO{.domain = MAP, .action = OPEN_WORLD_MAP});
        return true;
    }
    return false;
}


std::pair<int, int> InputHandler::to_world(const EntityRender& player, int screen_x,
                                           int screen_y) const {
    const int logical_width = static_cast<int>(WINDOW_WIDTH / CAMERA_ZOOM);
    const int logical_height = static_cast<int>(WINDOW_HEIGHT / CAMERA_ZOOM);
    int camera_x = player.x + SPRITE_DRAW_WIDTH / 2 - logical_width / 2;
    int camera_y = player.y + SPRITE_DRAW_HEIGHT / 2 - logical_height / 2;
    const size_t zone_index = game_state.get_current_zone();
    const Zone* zone =
            zone_index < world_map.zone_count() ? &world_map.get_zone(zone_index) : nullptr;
    const int zone_width =
            zone ? zone->get_cols() * MapConstants::TILE_SIZE : MapConstants::MAP_WIDTH;
    const int zone_height =
            zone ? zone->get_rows() * MapConstants::TILE_SIZE : MapConstants::MAP_HEIGHT;
    camera_x = std::clamp(camera_x, 0, std::max(0, zone_width - logical_width));
    camera_y = std::clamp(camera_y, 0, std::max(0, zone_height - logical_height));
    return {static_cast<int>(screen_x / CAMERA_ZOOM) + camera_x,
            static_cast<int>(screen_y / CAMERA_ZOOM) + camera_y};
}

std::optional<int> InputHandler::furniture_at(const std::unordered_map<int, EntityRender>& entities,
                                              int world_x, int world_y, bool include_bed) const {
    for (const auto& [render_id, entity]: entities) {
        const bool own_bed = include_bed && entity.type == ENTITY_TYPE_BED && entity.id == my_id;
        if (entity.type != ENTITY_TYPE_FURNITURE && !own_bed)
            continue;
        if (world_x >= entity.x && world_x < entity.x + entity.width && world_y >= entity.y &&
            world_y < entity.y + entity.height)
            return render_id;
    }
    return std::nullopt;
}

void InputHandler::move_selected_furniture(const EntityRender& selected, int world_x, int world_y) {
    const bool is_bed = selected.type == ENTITY_TYPE_BED;
    outgoing.push(OperationDTO{.domain = INTERACT,
                               .action = DECORATION,
                               .sub_action = is_bed ? BED_MOVE : DECORATION_MOVE,
                               .target_id = static_cast<uint16_t>(is_bed ? 0 : selected.id),
                               .pos_x = static_cast<uint16_t>(std::max(0, world_x)),
                               .pos_y = static_cast<uint16_t>(std::max(0, world_y))});
}

void InputHandler::place_selected_furniture_item(int world_x, int world_y) {
    const size_t slot = game_state.get_selected_inventory_slot();
    const std::vector<InventorySlotDTO> inventory = game_state.get_player_inventory(my_id);
    if (slot >= inventory.size() || inventory[slot].quantity == 0)
        return;
    const uint16_t item = inventory[slot].item_id;
    if (item < ITEM_TABLE || item > ITEM_ARMCHAIR)
        return;
    outgoing.push(OperationDTO{.domain = INTERACT,
                               .action = INVENTORY,
                               .sub_action = FURNITURE,
                               .target_id = static_cast<uint16_t>(slot),
                               .pos_x = static_cast<uint16_t>(std::max(0, world_x)),
                               .pos_y = static_cast<uint16_t>(std::max(0, world_y))});
}


void InputHandler::poll_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            is_running = false;
        } else if (event.type == SDL_MOUSEMOTION) {
            mouse_x = event.motion.x;
            mouse_y = event.motion.y;
        } else if (game_state.is_endgame_open()) {
            if (event.type == SDL_KEYDOWN)
                handle_keydown(event);
            else if (event.type == SDL_KEYUP)
                release_movement_key(event.key.keysym.sym);
            else if (event.type == SDL_MOUSEWHEEL)
                game_state.scroll_endgame(-event.wheel.y * 60);
        } else if (handle_world_map_key(event)) {
        } else if (event.type == SDL_KEYDOWN || event.type == SDL_TEXTINPUT) {
            handle_keydown(event);
        } else if (event.type == SDL_MOUSEWHEEL && !menu_open && !chest_open && !writing_chat) {
            game_state.scroll_merchant_catalog(-event.wheel.y * 60);
        } else if (event.type == SDL_KEYUP) {
            release_movement_key(event.key.keysym.sym);
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
            handle_mouse_click(event);
        } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT) {
            handle_right_click(event);
        }
    }
    sync_movement();
}
