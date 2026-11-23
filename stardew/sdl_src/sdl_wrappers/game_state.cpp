#include "game_state.h"

#include <algorithm>
#include <chrono>
#include <utility>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

std::string GameState::direction_to_state(uint8_t direction) {
    switch (direction) {
        case DOWN:
            return DOWN_MOVEMENT_STR;
        case RIGHT:
            return RIGHT_MOVEMENT_STR;
        case UP:
            return UP_MOVEMENT_STR;
        case LEFT:
            return LEFT_MOVEMENT_STR;
        default:
            return DOWN_MOVEMENT_STR;
    }
}

bool GameState::did_player_take_damage() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_took_damage_flag;
}

bool GameState::did_enemy_take_damage() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.enemy_took_damage_flag;
}

bool GameState::did_player_exchange_money() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_do_money_exchange;
}

bool GameState::is_menu_open() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.open_menu;
}

bool GameState::is_menu_active() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.menu_active;
}

bool GameState::did_player_water() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_water_flag;
}

bool GameState::did_player_click() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_click;
}

bool GameState::did_player_pickup_item() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_pickup_item;
}

bool GameState::did_player_milk() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_milk;
}

bool GameState::did_player_cut() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_cut;
}

bool GameState::did_player_discover_mineral() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.player_discover_mineral;
}

void GameState::set_center_completed() {
    std::lock_guard<std::mutex> lock(m);
    center_completed = true;
}

bool GameState::is_center_completed() {
    std::lock_guard<std::mutex> lock(m);
    return center_completed;
}

void GameState::open_endgame(const ServerResponseDTO& response) {
    std::lock_guard<std::mutex> lock(m);
    center_completed = true;
    endgame_bundles = response.bundles;
    endgame_multiplayer = response.multiplayer;
    endgame_day = response.day;
    endgame_participants = response.participants;
    endgame_scroll = 0;
    endgame_scroll_max = 0;
    bundles_panel_open = false;
    endgame_open = true;
}

void GameState::close_endgame() {
    std::lock_guard<std::mutex> lock(m);
    endgame_open = false;
}

bool GameState::is_endgame_open() {
    std::lock_guard<std::mutex> lock(m);
    return endgame_open;
}

ServerResponseDTO GameState::get_endgame() {
    std::lock_guard<std::mutex> lock(m);
    ServerResponseDTO response{};
    response.multiplayer = endgame_multiplayer;
    response.day = endgame_day;
    response.participants = endgame_participants;
    response.bundles = endgame_bundles;
    return response;
}

int GameState::get_endgame_scroll() {
    std::lock_guard<std::mutex> lock(m);
    return endgame_scroll;
}

void GameState::scroll_endgame(int delta) {
    std::lock_guard<std::mutex> lock(m);
    endgame_scroll = std::clamp(endgame_scroll + delta, 0, endgame_scroll_max);
}

void GameState::set_endgame_scroll_max(int maximum) {
    std::lock_guard<std::mutex> lock(m);
    endgame_scroll_max = std::max(0, maximum);
    endgame_scroll = std::min(endgame_scroll, endgame_scroll_max);
}

void GameState::set_interaction_hint(uint8_t hint) {
    std::lock_guard<std::mutex> lock(m);
    interaction_hint = hint;
}

uint8_t GameState::get_interaction_hint() {
    std::lock_guard<std::mutex> lock(m);
    return interaction_hint;
}

void GameState::set_water_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_water_flag = true;
}

void GameState::set_menu_open_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.open_menu = true;
    sound_chart.menu_active = true;
}

void GameState::set_cut_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_cut = true;
}

void GameState::set_discover_mineral_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_discover_mineral = true;
}

void GameState::close_menu() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.open_menu = false;
    sound_chart.menu_active = false;
}

void GameState::clear_player_damage_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_took_damage_flag = false;
}

void GameState::clear_enemy_damage_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.enemy_took_damage_flag = false;
}

void GameState::clear_money_exchange_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_do_money_exchange = false;
}

void GameState::clear_menu_open_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.open_menu = false;
}

void GameState::clear_water_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_water_flag = false;
}

bool GameState::is_chest_active() {
    std::lock_guard<std::mutex> lock(m);
    return sound_chart.chest_active;
}

void GameState::set_click_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_click = true;
}

void GameState::clear_click_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_click = false;
}

void GameState::set_pickup_item_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_pickup_item = true;
}

void GameState::clear_pickup_item_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_pickup_item = false;
}

void GameState::set_milk_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_milk = true;
}

void GameState::clear_milk_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_milk = false;
}

void GameState::clear_cut_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_cut = false;
}

void GameState::clear_discover_mineral_flag() {
    std::lock_guard<std::mutex> lock(m);
    sound_chart.player_discover_mineral = false;
}

void GameState::update_entity_position(int id, int x, int y, uint8_t direction) {
    std::lock_guard<std::mutex> lock(m);
    EntityRender& entity = entities[id];
    if (entity.x != x || entity.y != y)
        entity.moving_since = std::chrono::steady_clock::now();
    entity.x = x;
    entity.y = y;
    entity.direction = direction_to_state(direction);
}

void GameState::update_entity_health(int id, uint8_t health) {
    std::lock_guard<std::mutex> lock(m);
    auto entity = entities.find(id);
    if (entity != entities.end() && static_cast<int>(health) < entity->second.hp)
        entity->second.damaged_at = std::chrono::steady_clock::now();
    entities[id].hp = static_cast<int>(health);
}

void GameState::update_entity_energy(int id, uint8_t energy) {
    std::lock_guard<std::mutex> lock(m);
    entities[id].energy = static_cast<int>(energy);
}

void GameState::update_entity_gold(int id, uint16_t gold) {
    std::lock_guard<std::mutex> lock(m);
    auto entity = entities.find(id);
    if (entity != entities.end() && static_cast<int>(gold) != entity->second.gold) {
        sound_chart.player_do_money_exchange = true;
    }
    entities[id].gold = static_cast<int>(gold);
}

void GameState::update_time(uint16_t day, uint8_t hour, uint8_t minute) {
    std::lock_guard<std::mutex> lock(m);
    if (day != time.day)
        waiting_for_day = false;
    time = {day, hour, minute};
}

void GameState::set_waiting_for_day(bool waiting) {
    std::lock_guard<std::mutex> lock(m);
    waiting_for_day = waiting;
}

bool GameState::is_waiting_for_day() {
    std::lock_guard<std::mutex> lock(m);
    return waiting_for_day;
}

bool GameState::is_unconscious(int id) {
    std::lock_guard<std::mutex> lock(m);
    auto entity = entities.find(id);
    return entity != entities.end() && entity->second.state == ENTITY_STATE_UNCONSCIOUS;
}

GameTime GameState::get_time() {
    std::lock_guard<std::mutex> lock(m);
    return time;
}

void GameState::set_current_zone(uint8_t zone) {
    std::lock_guard<std::mutex> lock(m);
    current_zone = zone;
}

uint8_t GameState::get_current_zone() {
    std::lock_guard<std::mutex> lock(m);
    return current_zone;
}

void GameState::pass_out_entity(int id) {
    std::lock_guard<std::mutex> lock(m);
    entities[id].state = ENTITY_STATE_UNCONSCIOUS;
}

void GameState::update_entity_stats(int id, uint16_t hp, uint16_t energy, uint16_t gold,
                                    bool unconscious) {
    std::lock_guard<std::mutex> lock(m);

    if (entities.find(id) != entities.end()) {
        int hp_viejo = entities[id].hp;
        if (static_cast<int>(hp) < hp_viejo) {
            entities[id].damaged_at = std::chrono::steady_clock::now();
            if (entities[id].type == ENTITY_TYPE_PLAYER) {
                sound_chart.player_took_damage_flag = true;
            } else if (entities[id].type == ENTITY_TYPE_MONSTER) {
                sound_chart.enemy_took_damage_flag = true;
            }
        }
    }

    entities[id].hp = static_cast<int>(hp);
    entities[id].energy = static_cast<int>(energy);
    entities[id].gold = static_cast<int>(gold);
    if (unconscious)
        entities[id].state = ENTITY_STATE_UNCONSCIOUS;
    else if (entities[id].state == ENTITY_STATE_UNCONSCIOUS)
        entities[id].state = ENTITY_STATE_IDLE;
}

void GameState::add_chat_message(const std::string& message) {
    add_chat_message("", message, false);
}

void GameState::add_chat_message(const std::string& sender, const std::string& message,
                                 bool is_private, bool is_own) {
    std::lock_guard<std::mutex> lock(m);
    chat_messages.push_back(
            ChatMessage{sender, message, is_private, is_own, std::chrono::steady_clock::now()});
    if (chat_messages.size() > CHAT_HISTORY_SIZE)
        chat_messages.erase(chat_messages.begin());
}

std::vector<ChatMessage> GameState::get_chat_messages() {
    std::lock_guard<std::mutex> lock(m);
    return chat_messages;
}

void GameState::set_chat_draft(std::optional<std::string> draft) {
    std::lock_guard<std::mutex> lock(m);
    chat_draft = std::move(draft);
}

std::optional<std::string> GameState::get_chat_draft() {
    std::lock_guard<std::mutex> lock(m);
    return chat_draft;
}

void GameState::open_merchant(uint16_t id, const std::string& name, const std::string& greeting,
                              const std::vector<std::string>& commands) {
    std::lock_guard<std::mutex> lock(m);
    merchant_dialog =
            MerchantDialog{.id = id, .name = name, .greeting = greeting, .commands = commands};
}

void GameState::close_merchant() {
    std::lock_guard<std::mutex> lock(m);
    merchant_dialog.reset();
}

std::optional<MerchantDialog> GameState::get_merchant_dialog() {
    std::lock_guard<std::mutex> lock(m);
    return merchant_dialog;
}

void GameState::set_merchant_catalog(uint16_t merchant_id, const std::string& catalog,
                                     const std::vector<CatalogEntryDTO>& entries) {
    std::lock_guard<std::mutex> lock(m);
    if (!merchant_dialog || merchant_dialog->id != merchant_id)
        return;
    merchant_dialog->catalog = catalog;
    merchant_dialog->catalog_entries = entries;
    merchant_dialog->catalog_scroll = 0;
    merchant_dialog->catalog_scroll_max = 0;
}

void GameState::scroll_merchant_catalog(int delta) {
    std::lock_guard<std::mutex> lock(m);
    if (merchant_dialog && merchant_dialog->catalog)
        merchant_dialog->catalog_scroll = std::clamp(merchant_dialog->catalog_scroll + delta, 0,
                                                     merchant_dialog->catalog_scroll_max);
}

void GameState::set_merchant_catalog_scroll_max(uint16_t merchant_id, int maximum) {
    std::lock_guard<std::mutex> lock(m);
    if (!merchant_dialog || merchant_dialog->id != merchant_id || !merchant_dialog->catalog)
        return;
    merchant_dialog->catalog_scroll_max = std::max(0, maximum);
    merchant_dialog->catalog_scroll =
            std::min(merchant_dialog->catalog_scroll, merchant_dialog->catalog_scroll_max);
}

void GameState::set_merchant_catalog_hitboxes(uint16_t merchant_id,
                                              std::vector<CatalogHitbox> hitboxes) {
    std::lock_guard<std::mutex> lock(m);
    if (!merchant_dialog || merchant_dialog->id != merchant_id)
        return;
    merchant_dialog->catalog_hitboxes = std::move(hitboxes);
}

std::unordered_map<int, EntityRender> GameState::get_copy() {
    std::lock_guard<std::mutex> lock(m);
    return entities;
}

// Clave en `entities` para cada tipo. Los jugadores usan su id real, para que
// find(my_id) y los update_*(actor_id) funcionen; el resto lleva un offset para no
// chocar con ellos (la cama viaja con entity_id = id de su dueño).
static int render_id_for(const EntityDTO& entity) {
    switch (entity.type) {
        case ENTITY_TYPE_NPC:
            return NPC_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_BED:
            return BED_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_MONSTER:
            return MONSTER_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_SOIL:
            return SOIL_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_CHEST:
            return CHEST_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_ANIMAL:
            return ANIMAL_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_ROCK:
            return ROCK_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_FURNITURE:
            return FURNITURE_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_FLAME:
            return FLAME_RENDER_ID_OFFSET + entity.entity_id;
        case ENTITY_TYPE_TRAP:
            return TRAP_RENDER_ID_OFFSET + entity.entity_id;
        default:
            return static_cast<int>(entity.entity_id);
    }
}

std::vector<InventorySlotDTO> GameState::get_player_inventory(int player_id) {
    std::lock_guard<std::mutex> lock(m);

    auto it = players_inventories.find(player_id);
    if (it != players_inventories.end()) {
        return it->second;
    }

    return std::vector<InventorySlotDTO>();
}

void GameState::update_inventory(int player_id,
                                 const std::vector<InventorySlotDTO>& new_inventory) {
    std::lock_guard<std::mutex> lock(m);

    players_inventories[player_id] = new_inventory;
}

void GameState::open_chest(uint16_t chest_id, const std::vector<InventorySlotDTO>& items) {
    std::lock_guard<std::mutex> lock(m);
    open_chest_id = chest_id;
    chest_inventory = items;
    chest_inventory.resize(CHEST_SLOT_COUNT);
    chest_open = true;
    sound_chart.chest_active = true;
}

void GameState::close_chest() {
    std::lock_guard<std::mutex> lock(m);
    chest_open = false;
    sound_chart.chest_active = false;
    chest_inventory.clear();
}

void GameState::set_bundles(const std::vector<BundleDTO>& new_bundles) {
    std::lock_guard<std::mutex> lock(m);
    bundles = new_bundles;
}

std::vector<BundleDTO> GameState::get_bundles() {
    std::lock_guard<std::mutex> lock(m);
    return bundles;
}

void GameState::open_bundles_panel() {
    std::lock_guard<std::mutex> lock(m);
    bundles_panel_open = true;
}

void GameState::close_bundles_panel() {
    std::lock_guard<std::mutex> lock(m);
    bundles_panel_open = false;
}

bool GameState::is_bundles_panel_open() {
    std::lock_guard<std::mutex> lock(m);
    return bundles_panel_open;
}

bool GameState::is_chest_open() {
    std::lock_guard<std::mutex> lock(m);
    return chest_open;
}

uint16_t GameState::get_open_chest_id() {
    std::lock_guard<std::mutex> lock(m);
    return open_chest_id;
}

std::vector<InventorySlotDTO> GameState::get_chest_inventory() {
    std::lock_guard<std::mutex> lock(m);
    return chest_inventory;
}

void GameState::set_selected_furniture(std::optional<int> render_id) {
    std::lock_guard<std::mutex> lock(m);
    selected_furniture = render_id;
}

std::optional<int> GameState::get_selected_furniture() const {
    std::lock_guard<std::mutex> lock(m);
    return selected_furniture;
}

void GameState::set_selected_inventory_slot(size_t slot) {
    std::lock_guard<std::mutex> lock(m);
    selected_inventory_slot = slot;
}

size_t GameState::get_selected_inventory_slot() {
    std::lock_guard<std::mutex> lock(m);
    return selected_inventory_slot;
}


static EntityRender to_render(const EntityDTO& entity, const std::string& direction) {
    EntityRender render;
    render.id = static_cast<int>(entity.entity_id);
    render.type = entity.type;
    render.kind = entity.kind;
    render.x = static_cast<int>(entity.pos_x);
    render.y = static_cast<int>(entity.pos_y);
    render.width = entity.width;
    render.height = entity.height;
    render.hp = static_cast<int>(entity.hp);
    render.energy = static_cast<int>(entity.energy);
    render.max_hp = static_cast<int>(entity.max_hp);
    render.max_energy = static_cast<int>(entity.max_energy);
    render.gold = static_cast<int>(entity.gold);
    render.name = entity.name;
    render.direction = direction;
    render.state = entity.state;
    render.watered = entity.watered;
    render.held_tool = entity.held_tool;
    render.tool_uses = entity.tool_uses;
    render.skin = entity.skin;
    return render;
}

static std::chrono::steady_clock::time_point next_tool_swing(const EntityRender& previous,
                                                             const EntityDTO& entity) {
    if (entity.type == ENTITY_TYPE_PLAYER && entity.tool_uses != previous.tool_uses)
        return std::chrono::steady_clock::now();
    return previous.tool_swing_start;
}

void GameState::update_entities(const std::vector<EntityDTO>& changed) {
    std::lock_guard<std::mutex> lock(m);
    for (const auto& entity: changed) {
        const int render_id = render_id_for(entity);
        auto existing = entities.find(render_id);
        auto damaged_at = std::chrono::steady_clock::time_point{};
        auto tool_swing_start = std::chrono::steady_clock::time_point{};
        if (existing != entities.end() && existing->second.type == entity.type) {
            damaged_at = existing->second.damaged_at;
            tool_swing_start = next_tool_swing(existing->second, entity);
            if ((entity.type == ENTITY_TYPE_MONSTER || entity.type == ENTITY_TYPE_PLAYER) &&
                static_cast<int>(entity.hp) < existing->second.hp) {
                damaged_at = std::chrono::steady_clock::now();
                if (entity.type == ENTITY_TYPE_MONSTER)
                    sound_chart.enemy_took_damage_flag = true;
            }
        }
        EntityRender& current = entities[render_id];
        if (current.x != static_cast<int>(entity.pos_x) ||
            current.y != static_cast<int>(entity.pos_y))
            current.moving_since = std::chrono::steady_clock::now();
        // ENTITY_UPDATE viaja sin skin: se conserva la que llego en el snapshot
        std::vector<SkinLayerDTO> skin = std::move(current.skin);
        auto moving_since = current.moving_since;
        current = to_render(entity, direction_to_state(entity.direction));
        current.moving_since = moving_since;
        current.tool_swing_start = tool_swing_start;
        if (current.skin.empty())
            current.skin = std::move(skin);
    }
}

void GameState::set_loot(const std::vector<LootDTO>& zone_loot) {
    std::lock_guard<std::mutex> lock(m);
    loot = zone_loot;
}

std::vector<LootDTO> GameState::get_loot() {
    std::lock_guard<std::mutex> lock(m);
    return loot;
}

void GameState::set_multiplayer_code(const std::string& code) {
    std::lock_guard<std::mutex> lock(m);
    multiplayer_code = code;
}

std::string GameState::get_multiplayer_code() {
    std::lock_guard<std::mutex> lock(m);
    return multiplayer_code;
}

void GameState::open_gift_offer(const GiftOffer& offer) {
    std::lock_guard<std::mutex> lock(m);
    gift_offer = offer;
}

void GameState::close_gift_offer() {
    std::lock_guard<std::mutex> lock(m);
    gift_offer.reset();
}

void GameState::set_gift_offer_error(const std::string& message) {
    std::lock_guard<std::mutex> lock(m);
    if (gift_offer)
        gift_offer->error_message = message;
}

std::optional<GiftOffer> GameState::get_gift_offer() {
    std::lock_guard<std::mutex> lock(m);
    return gift_offer;
}

void GameState::update_world(const std::vector<EntityDTO>& world) {
    std::lock_guard<std::mutex> lock(m);
    std::unordered_map<int, EntityRender> updated;
    for (const auto& entity: world) {
        const int render_id = render_id_for(entity);
        EntityRender render = to_render(entity, direction_to_state(entity.direction));
        auto existing = entities.find(render_id);
        if (existing != entities.end() && existing->second.type == entity.type) {
            render.damaged_at = existing->second.damaged_at;
            render.tool_swing_start = next_tool_swing(existing->second, entity);
            if ((entity.type == ENTITY_TYPE_MONSTER || entity.type == ENTITY_TYPE_PLAYER) &&
                render.hp < existing->second.hp)
                render.damaged_at = std::chrono::steady_clock::now();
        }
        updated.emplace(render_id, std::move(render));
    }
    entities = std::move(updated);
}

void GameState::start_tool_swing() {
    std::lock_guard<std::mutex> lock(m);
    tool_swing_start = std::chrono::steady_clock::now();
}

std::chrono::steady_clock::time_point GameState::get_tool_swing_start() const {
    std::lock_guard<std::mutex> lock(m);
    return tool_swing_start;
}

void GameState::set_player_locations(const std::vector<PlayerLocationDTO>& locations) {
    std::lock_guard<std::mutex> lock(m);
    player_locations = locations;
}

std::vector<PlayerLocationDTO> GameState::get_player_locations() {
    std::lock_guard<std::mutex> lock(m);
    return player_locations;
}

void GameState::toggle_world_map() {
    std::lock_guard<std::mutex> lock(m);
    world_map_open = !world_map_open;
}

void GameState::close_world_map() {
    std::lock_guard<std::mutex> lock(m);
    world_map_open = false;
}

bool GameState::is_world_map_open() {
    std::lock_guard<std::mutex> lock(m);
    return world_map_open;
}
