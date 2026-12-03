#ifndef SDL_STRUCTS_H
#define SDL_STRUCTS_H

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../common_src/dtos.h"
#include "../common_src/zone.h"

struct ItemTexture {
    std::shared_ptr<SDL2pp::Texture> texture;
    SDL2pp::Rect source;
    bool has_source_rect;
};

struct ChatMessage {
    std::string sender;
    std::string text;
    bool is_private;
    bool is_own;
    std::chrono::steady_clock::time_point created_at;
};

struct GameTime {
    uint16_t day = 1;
    uint8_t hour = 6;
    uint8_t minute = 0;
};

struct CatalogHitbox {
    SDL2pp::Rect area;
    CatalogEntryDTO entry;
};

struct MerchantDialog {
    uint16_t id = 0;
    std::string name;
    std::string greeting;
    std::vector<std::string> commands;
    std::optional<std::string> catalog = std::nullopt;
    std::vector<CatalogEntryDTO> catalog_entries = {};
    std::vector<CatalogHitbox> catalog_hitboxes = {};
    int catalog_scroll = 0;
    int catalog_scroll_max = 0;
};

struct EntityRender {
    int id;
    uint8_t type;
    uint8_t kind;
    int x;
    int y;
    int width;
    int height;
    int hp;
    int energy;
    int max_hp;
    int max_energy;
    int gold;
    std::string name;
    std::string direction;
    uint8_t state;
    bool watered = false;
    std::chrono::steady_clock::time_point damaged_at{};
    std::chrono::steady_clock::time_point moving_since{};
    uint16_t held_tool = 0;
    uint8_t tool_uses = 0;
    std::chrono::steady_clock::time_point tool_swing_start{};
    std::vector<SkinLayerDTO> skin;
};

struct SoundChart {
    bool player_took_damage_flag = false;
    bool enemy_took_damage_flag = false;
    bool player_do_money_exchange = false;
    bool open_menu = false;
    bool menu_active = false;
    bool player_water_flag = false;
    bool player_till = false;
    bool chest_active = false;
    bool player_click = false;
    bool player_pickup_item = false;
    bool player_milk = false;
    bool player_cut = false;
    bool player_discover_mineral = false;
};

struct EnemyStrip {
    std::string path;
    int frames;
    int frame_width;
    bool one_file_per_frame = false;
};

struct EnemySprite {
    EnemyStrip idle;
    EnemyStrip move;
    EnemyStrip hurt;
    int x, y, width, height;
};

struct RockFrame {
    int x, dy, w, h;
};

struct GiftOffer {
    uint16_t giver_id = 0;
    std::string giver_name;
    InventorySlotDTO item;
    std::string message;
    std::string error_message;
};

struct SoundTrigger {
    std::function<bool()> check_and_clear_condition;
    std::string sound_id;
};

struct ZoneView {
    const Zone* zone;
    int x;
    int y;
    int cell;
};

struct PointOfInterest {
    const char* type;
    const char* label;
};

struct DepthEntry {
    int foot;
    int id;
    const EntityRender* entity;
};

struct ChatLine {
    std::optional<SDL2pp::Texture> sender;
    SDL2pp::Texture text;
    Uint8 alpha;
};

#endif
