#include "camera_renderer.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

#include "../../common_src/fence_pieces.h"
#include "../../common_src/map_constants.h"
#include "../sdl_constants.h"
#include "../sdl_structs.h"

using namespace MapConstants;
using namespace SDL_Constants;

CameraRenderer::CameraRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                               GameState& game_state, int id, const WorldMap& world_map):
        renderer(renderer),
        texture_manager(texture_manager),
        game_state(game_state),
        my_id(id),
        world_map(world_map),
        catalog(TileCatalog::load("assets/tiles.toml")),
        player_sprite(renderer, texture_manager),
        player_name_font(CHAT_FONT_PATH, PLAYER_NAME_FONT_SIZE) {
    texture_manager.get_texture(CLINT_PATH);
    SDL_RendererInfo info;
    renderer.GetInfo(info);
    can_cache_backgrounds = (info.flags & SDL_RENDERER_TARGETTEXTURE) != 0;
    max_texture_width = info.max_texture_width;
    max_texture_height = info.max_texture_height;
}

const char* CameraRenderer::texture_path_for_entity(const EntityRender& entity) const {
    switch (entity.id) {
        case NPC_MARNIE:
            return MARNIE_PATH;
        case NPC_PIERRE:
            return PIERRE_PATH;
        case NPC_ROBIN:
            return ROBIN_PATH;
        case NPC_CLINT:
        default:
            return CLINT_PATH;
    }
}

int CameraRenderer::render_direction(std::string direction) const {
    if (direction == RIGHT_MOVEMENT_STR) {
        return RIGHT_MOVEMENT;
    } else if (direction == UP_MOVEMENT_STR) {
        return UP_MOVEMENT;
    } else if (direction == LEFT_MOVEMENT_STR) {
        return LEFT_MOVEMENT;
    }
    return DOWN_MOVEMENT;
}

void CameraRenderer::render_bed(const EntityRender& bed, const SDL2pp::Rect& camera) {
    auto textura = texture_manager.get_texture(PATH_BED);
    textura->SetColorMod(255, 255, 255);
    SDL2pp::Rect src_rect(BED_SRC_X, BED_SRC_Y, BED_SRC_W, BED_SRC_H);
    const int width = std::max<int>(bed.width, BED_SRC_W * 2);
    const int height = std::max<int>(bed.height, BED_SRC_H * 2);
    SDL2pp::Rect dst_rect(bed.x + (bed.width - width) / 2 - camera.x,
                          bed.y + bed.height - height - camera.y, width, height);
    renderer.Copy(*textura, src_rect, dst_rect);
}

// El sprite se escala x2 (16 px del tileset = 1 baldosa) y se apoya sobre la base del mueble,
// como las entidades del mapa: puede sobresalir hacia arriba de la baldosa que ocupa.
void CameraRenderer::render_furniture(const EntityRender& furniture, const SDL2pp::Rect& camera) {
    const ItemTexture sprite = texture_manager.get_item_texture(furniture.kind);
    sprite.texture->SetColorMod(255, 255, 255);
    const int width = std::max(furniture.width, sprite.source.w * 2);
    const int height = std::max(furniture.height, sprite.source.h * 2);
    const SDL2pp::Rect destination(furniture.x + (furniture.width - width) / 2 - camera.x,
                                   furniture.y + furniture.height - height - camera.y, width,
                                   height);
    renderer.Copy(*sprite.texture, sprite.source, destination);
}

void CameraRenderer::render_selection(const EntityRender& entity, const SDL2pp::Rect& camera) {
    renderer.SetDrawColor(FURNITURE_SELECTED_COLOR[0], FURNITURE_SELECTED_COLOR[1],
                          FURNITURE_SELECTED_COLOR[2], 255);
    renderer.DrawRect(
            SDL2pp::Rect(entity.x - camera.x, entity.y - camera.y, entity.width, entity.height));
}

void CameraRenderer::render_soil(const EntityRender& soil, const SDL2pp::Rect& camera) {
    const int x = soil.x - camera.x;
    const int y = soil.y - camera.y;
    auto texture = texture_manager.get_texture(soil.watered ? SOIL_WET_PATH : SOIL_DRY_PATH);
    renderer.Copy(*texture, SDL2pp::NullOpt, SDL2pp::Rect(x, y, TILE_SIZE, TILE_SIZE));

    if (soil.kind != ITEM_NONE)  // hay una semilla plantada
        render_crop(soil, x, y);
}

void CameraRenderer::render_crop(const EntityRender& soil, int x, int y) {
    const bool withered = soil.state == CROP_STATE_WITHERED;
    const int source_x = soil.state == CROP_STATE_SPROUT  ? CROP_STAGE_SPROUT_X :
                         soil.state == CROP_STATE_GROWING ? CROP_STAGE_GROWING_X :
                         soil.kind == ITEM_POTATO_SEED    ? CROP_STAGE_MATURE_POTATO_X :
                                                            CROP_STAGE_MATURE_X;
    const int source_y = crop_row(soil.kind) * CROP_SPRITE_HEIGHT;
    auto crops = texture_manager.get_texture(PATH_CROPS);
    // La hoja no trae sprite de cultivo seco: se reutiliza el maduro, apagado
    if (withered)
        crops->SetColorMod(140, 105, 70);
    else
        crops->SetColorMod(255, 255, 255);
    renderer.Copy(*crops, SDL2pp::Rect(source_x, source_y, CROP_SPRITE_WIDTH, CROP_SPRITE_HEIGHT),
                  SDL2pp::Rect(x, y - 10, TILE_SIZE, TILE_SIZE));
    crops->SetColorMod(255, 255, 255);

    const bool growing = soil.state == CROP_STATE_SPROUT || soil.state == CROP_STATE_GROWING;
    if (growing && !soil.watered)
        render_thirst_marker(x, y);
}

void CameraRenderer::render_thirst_marker(int x, int y) {
    auto icon = texture_manager.get_texture(PATH_ALERT_ICON);
    icon->SetColorMod(255, 255, 255);
    const int width = ALERT_ICON_WIDTH * ALERT_ICON_SCALE;
    const int height = ALERT_ICON_HEIGHT * ALERT_ICON_SCALE;
    renderer.Copy(*icon, SDL2pp::NullOpt,
                  SDL2pp::Rect(x + (TILE_SIZE - width) / 2, y - 10 - height, width, height));
}

int CameraRenderer::crop_row(uint8_t seed) const {
    switch (seed) {
        case ITEM_STRAWBERRY_SEED:
            return 0;
        case ITEM_SPRING_ONION_SEED:
            return 1;
        case ITEM_POTATO_SEED:
            return 2;
        case ITEM_PUMPKIN_SEED:
            return 3;
        default:
            return 0;
    }
}

void CameraRenderer::set_color_entity(SDL2pp::Texture& texture, EntityRender entity) const {
    texture.SetColorMod(255, 255, 255);
    if (entity.state == ENTITY_STATE_UNCONSCIOUS || entity.state == ENTITY_STATE_SLEEPING) {
        texture.SetColorMod(150, 150, 150);
    }
}

void CameraRenderer::draw_tile(uint16_t tile_id, const SDL2pp::Rect& destination) {
    const TileDef* tile = catalog.find_tile(tile_id);
    if (!tile)
        return;
    if (tile->sprite.sheet.empty()) {
        renderer.SetDrawColor(tile->color.r, tile->color.g, tile->color.b, 255);
        renderer.FillRect(destination);
        return;
    }
    auto texture = texture_manager.get_recolored_texture("assets/img/" + tile->sprite.sheet,
                                                         tile->recolor);
    texture->SetColorMod(255, 255, 255);
    renderer.Copy(*texture,
                  SDL2pp::Rect(tile->sprite.x, tile->sprite.y, tile->sprite.w, tile->sprite.h),
                  destination);
}

void CameraRenderer::draw_ground(const Zone& zone, int tile_x, int tile_y,
                                 const SDL2pp::Rect& destination) {
    const uint16_t id = zone.ground_at(tile_x, tile_y);
    const TileDef* tile = catalog.find_tile(id);
    if (!tile || tile->autotiles.empty() || tile->sprite.sheet.empty()) {
        draw_tile(id, destination);
        return;
    }

    auto neighbor = [&](int dx, int dy) -> uint16_t {
        const int x = tile_x + dx;
        const int y = tile_y + dy;
        return zone.in_bounds(x, y) ? zone.ground_at(x, y) : id;
    };
    auto pieces_against = [&](uint16_t other) -> const AutotileDef* {
        for (const AutotileDef& pieces: tile->autotiles)
            if (pieces.over == other)
                return &pieces;
        return nullptr;
    };

    const std::string sheet = "assets/img/" + tile->sprite.sheet;
    const int w = tile->sprite.w;
    const int h = tile->sprite.h;
    const int half_w = destination.w / 2;
    const int half_h = destination.h / 2;
    for (int qy: {-1, 1}) {      // -1: mitad de arriba, 1: mitad de abajo
        for (int qx: {-1, 1}) {  // -1: mitad izquierda, 1: mitad derecha
            const uint16_t vertical = neighbor(0, qy);
            const uint16_t horizontal = neighbor(qx, 0);
            const uint16_t diagonal = neighbor(qx, qy);

            const AutotileDef* pieces = nullptr;
            for (uint16_t other: {vertical, horizontal, diagonal}) {
                if (other != id && (pieces = pieces_against(other)))
                    break;
            }

            // Pieza entera de la que sale este cuarto, y con que colores
            int piece_x = tile->sprite.x;
            int piece_y = tile->sprite.y;
            const std::vector<ColorSwap>* swaps = &tile->recolor;
            if (pieces) {
                const bool v = vertical == pieces->over;
                const bool hz = horizontal == pieces->over;
                const int row = v ? (qy < 0 ? 0 : 2) : 1;
                const int col = hz ? (qx < 0 ? 0 : 2) : 1;
                if (row != 1 || col != 1 || diagonal != pieces->over) {
                    piece_x = pieces->block_x + col * w;
                    piece_y = pieces->block_y + row * h;
                } else {
                    piece_x = pieces->inner_x + (qx < 0 ? 0 : w);
                    piece_y = pieces->inner_y + (qy < 0 ? 0 : h);
                }
                swaps = &pieces->recolor;
            }

            auto texture = texture_manager.get_recolored_texture(sheet, *swaps);
            texture->SetColorMod(255, 255, 255);
            const SDL2pp::Rect from(piece_x + (qx < 0 ? 0 : w / 2), piece_y + (qy < 0 ? 0 : h / 2),
                                    w / 2, h / 2);
            const SDL2pp::Rect target(destination.x + (qx < 0 ? 0 : half_w),
                                      destination.y + (qy < 0 ? 0 : half_h), half_w, half_h);
            renderer.Copy(*texture, from, target);
        }
    }
}

void CameraRenderer::draw_fence(const Zone& zone, int tile_x, int tile_y,
                                const SDL2pp::Rect& destination) {
    const TileDef* tile = catalog.find_tile(FENCE_TILE_ID);
    if (!tile || tile->sprite.sheet.empty()) {
        draw_tile(FENCE_TILE_ID, destination);
        return;
    }
    const SheetPoint origin = fence_piece_origin(fence_piece(zone, tile_x, tile_y));
    auto texture = texture_manager.get_texture("assets/img/" + tile->sprite.sheet);
    texture->SetColorMod(255, 255, 255);
    renderer.Copy(*texture, SDL2pp::Rect(origin.x, origin.y, tile->sprite.w, tile->sprite.h),
                  destination);
}

void CameraRenderer::render_map(const Zone& zone, const SDL2pp::Rect& camera) {
    const int first_x = std::max(0, camera.x / TILE_SIZE);
    const int first_y = std::max(0, camera.y / TILE_SIZE);
    const int last_x = std::min(zone.get_cols() - 1, (camera.x + camera.w) / TILE_SIZE);
    const int last_y = std::min(zone.get_rows() - 1, (camera.y + camera.h) / TILE_SIZE);
    for (int tile_y = first_y; tile_y <= last_y; ++tile_y) {
        for (int tile_x = first_x; tile_x <= last_x; ++tile_x)
            draw_ground(zone, tile_x, tile_y,
                        SDL2pp::Rect(tile_x * TILE_SIZE - camera.x, tile_y * TILE_SIZE - camera.y,
                                     TILE_SIZE, TILE_SIZE));
    }
    if (!zone.get_backdrop().empty()) {
        auto backdrop = texture_manager.get_texture("assets/img/" + zone.get_backdrop());
        backdrop->SetColorMod(255, 255, 255);
        renderer.Copy(*backdrop, SDL2pp::NullOpt,
                      SDL2pp::Rect(-camera.x, -camera.y, zone.get_cols() * TILE_SIZE,
                                   zone.get_rows() * TILE_SIZE));
    }
    for (int tile_y = first_y; tile_y <= last_y; ++tile_y) {
        for (int tile_x = first_x; tile_x <= last_x; ++tile_x) {
            const SDL2pp::Rect destination(tile_x * TILE_SIZE - camera.x,
                                           tile_y * TILE_SIZE - camera.y, TILE_SIZE, TILE_SIZE);
            const uint16_t object = zone.object_at(tile_x, tile_y);
            if (object == FENCE_TILE_ID)
                draw_fence(zone, tile_x, tile_y, destination);
            else if (object != EMPTY_TILE)
                draw_tile(object, destination);
        }
    }
}

SDL2pp::Texture* CameraRenderer::zone_background(size_t zone_index, const Zone& zone) {
    auto cached = zone_backgrounds.find(zone_index);
    if (cached != zone_backgrounds.end())
        return &cached->second;

    const int width = zone.get_cols() * TILE_SIZE;
    const int height = zone.get_rows() * TILE_SIZE;
    const bool fits = (max_texture_width == 0 || width <= max_texture_width) &&
                      (max_texture_height == 0 || height <= max_texture_height);
    if (!can_cache_backgrounds || !fits || width <= 0 || height <= 0)
        return nullptr;

    SDL2pp::Texture background(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, width,
                               height);
    renderer.SetTarget(background);
    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();
    render_map(zone, SDL2pp::Rect(0, 0, width, height));
    renderer.SetTarget();

    return &zone_backgrounds.emplace(zone_index, std::move(background)).first->second;
}

void CameraRenderer::render_background(size_t zone_index, const Zone& zone,
                                       const SDL2pp::Rect& camera) {
    SDL2pp::Texture* background = zone_background(zone_index, zone);
    if (!background) {
        render_map(zone, camera);
        return;
    }
    const SDL2pp::Rect bounds(0, 0, zone.get_cols() * TILE_SIZE, zone.get_rows() * TILE_SIZE);
    const SDL2pp::Optional<SDL2pp::Rect> visible = camera.GetIntersection(bounds);
    if (!visible)
        return;
    renderer.Copy(*background, *visible,
                  SDL2pp::Rect(visible->x - camera.x, visible->y - camera.y, visible->w,
                               visible->h));
}

SDL2pp::Rect CameraRenderer::map_entity_area(const EntityPlacement& entity) const {
    const int foot_width = entity.w * TILE_SIZE;
    const int foot_height = entity.h * TILE_SIZE;
    const EntityDef* definition = catalog.find_entity(entity.type);
    if (!definition || definition->sprite.sheet.empty()) {
        return SDL2pp::Rect(entity.x * TILE_SIZE, entity.y * TILE_SIZE, foot_width, foot_height);
    }
    const SpriteRef& sprite = definition->sprite;
    const int width = std::max(foot_width, sprite.w * TILE_SIZE / 16);
    const int height = std::max(foot_height, sprite.h * TILE_SIZE / 16);
    return SDL2pp::Rect(entity.x * TILE_SIZE + (foot_width - width) / 2,
                        entity.y * TILE_SIZE + foot_height - height, width, height);
}

void CameraRenderer::render_map_entity(const EntityPlacement& entity, const SDL2pp::Rect& camera) {
    // Los NPC, las trampas y las camas las manda el servidor como entidades: no se dibujan dos
    // veces
    if (entity.type.rfind("npc_", 0) == 0 || entity.type.rfind(MAP_TRAP_PREFIX, 0) == 0 ||
        entity.type == BED_ENTITY)
        return;
    const EntityDef* definition = catalog.find_entity(entity.type);
    if (!definition) {
        return;
    }
    const SDL2pp::Rect area = map_entity_area(entity);
    const SDL2pp::Rect destination(area.x - camera.x, area.y - camera.y, area.w, area.h);
    if (destination.x + destination.w <= 0 || destination.y + destination.h <= 0 ||
        destination.x >= camera.w || destination.y >= camera.h) {
        return;
    }
    if (definition->sprite.sheet.empty()) {
        renderer.SetDrawColor(definition->color.r, definition->color.g, definition->color.b, 255);
        renderer.FillRect(destination);
        return;
    }
    const SpriteRef& sprite = definition->sprite;
    auto texture = texture_manager.get_texture("assets/img/" + sprite.sheet);
    texture->SetColorMod(255, 255, 255);
    const int flip = (sprite.flip_x ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE) |
                     (sprite.flip_y ? SDL_FLIP_VERTICAL : SDL_FLIP_NONE);
    renderer.Copy(*texture, SDL2pp::Rect(sprite.x, sprite.y, sprite.w, sprite.h), destination, 0.0,
                  SDL2pp::NullOpt, flip);
}

void CameraRenderer::render_map_entities(const Zone& zone, const SDL2pp::Rect& camera) {
    std::vector<const EntityPlacement*> ordered;
    for (const EntityPlacement& entity: zone.get_entities()) ordered.push_back(&entity);
    std::stable_sort(ordered.begin(), ordered.end(), [](const auto* first, const auto* second) {
        return first->y + first->h < second->y + second->h;
    });
    for (const EntityPlacement* entity: ordered) render_map_entity(*entity, camera);

    if (zone.get_kind() != ZoneKind::Mine)
        return;
    for (const std::string type: {"ladder_up", "ladder_down"}) {
        const bool present =
                std::any_of(zone.get_entities().begin(), zone.get_entities().end(),
                            [&type](const EntityPlacement& entity) { return entity.type == type; });
        if (present)
            continue;
        EntityPlacement ladder{};
        ladder.type = type;
        ladder.x = zone.get_cols() / 2;
        ladder.y = type == "ladder_up" ? std::max(0, zone.get_rows() / 2 - 1) :
                                         std::min(zone.get_rows() - 1, zone.get_rows() / 2);
        render_map_entity(ladder, camera);
    }
}

void CameraRenderer::render_entities_in_front(const Zone& zone,
                                              const std::unordered_map<int, EntityRender>& entities,
                                              const SDL2pp::Rect& camera) {
    for (const EntityPlacement& placed: zone.get_entities()) {
        const EntityDef* definition = catalog.find_entity(placed.type);
        if (!definition || !definition->solid)
            continue;
        // La base es donde termina lo solido: un personaje con los pies mas arriba esta detras.
        const SolidArea solid = definition->solid_area_at(placed.x, placed.y, placed.w, placed.h);
        const int base_y = (solid.y + solid.h) * TILE_SIZE;
        const SDL2pp::Rect area = map_entity_area(placed);

        for (const auto& [id, character]: entities) {
            const bool is_character =
                    character.type == ENTITY_TYPE_PLAYER || character.type == ENTITY_TYPE_NPC ||
                    character.type == ENTITY_TYPE_MONSTER || character.type == ENTITY_TYPE_ANIMAL;
            if (!is_character)
                continue;
            // Con la misma caja de pies con la que choca en el servidor: pegado a una pared, el
            // borde del sprite se mete en el dibujo del edificio pero no por eso esta detras
            const int feet_y = character.y + PLAYER_HEIGHT;
            const bool behind = feet_y <= base_y;
            const bool overlaps = character.x + FEET_INSET_X < area.x + area.w &&
                                  character.x + PLAYER_WIDTH - FEET_INSET_X > area.x &&
                                  character.y < area.y + area.h && feet_y > area.y;
            if (behind && overlaps) {
                render_map_entity(placed, camera);
                break;
            }
        }
    }
}

void CameraRenderer::render_pj(EntityRender entity, SDL2pp::Texture& texture,
                               const SDL2pp::Rect& camera) {
    int direction_row = render_direction(entity.direction);

    SDL2pp::Rect src_rect(SPRITE_SOURCE_X, direction_row * SPRITE_FRAME_HEIGHT, SPRITE_SOURCE_WIDTH,
                          SPRITE_SOURCE_HEIGHT);

    SDL2pp::Rect dst_rect((entity.x) - camera.x, ((entity.y) + SPRITE_DRAW_OFFSET_Y) - camera.y,
                          SPRITE_DRAW_WIDTH, SPRITE_DRAW_HEIGHT);

    set_color_entity(texture, entity);

    renderer.Copy(texture, src_rect, dst_rect);
}

bool CameraRenderer::is_damage_flash_active(const EntityRender& entity) const {
    return entity.damaged_at != std::chrono::steady_clock::time_point{} &&
           std::chrono::steady_clock::now() - entity.damaged_at < std::chrono::milliseconds(250);
}

bool CameraRenderer::is_walking(const EntityRender& entity) const {
    return entity.moving_since != std::chrono::steady_clock::time_point{} &&
           std::chrono::steady_clock::now() - entity.moving_since <=
                   std::chrono::milliseconds(WALK_STOP_MS);
}

int CameraRenderer::foot_y(const EntityRender& entity) const {
    switch (entity.type) {
        case ENTITY_TYPE_MONSTER:
            return entity.y + sprite_for_enemy(entity.kind).height * ENEMY_DRAW_SCALE;
        case ENTITY_TYPE_ANIMAL:
            return entity.y + (entity.kind == ANIMAL_COW ? COW_FRAME_SIZE : CHICKEN_FRAME_SIZE) *
                                      ANIMAL_DRAW_SCALE;
        case ENTITY_TYPE_FLAME:
            return entity.y + FLAME_DRAW_SIZE / 2;
        default:
            return entity.y + SPRITE_DRAW_OFFSET_Y + SPRITE_DRAW_HEIGHT;
    }
}

int CameraRenderer::walk_frame_column(const EntityRender& entity) const {
    if (!is_walking(entity))
        return 0;
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                    std::chrono::steady_clock::now().time_since_epoch())
                                    .count();
    return WALK_CYCLE_COLUMNS[(elapsed_ms / WALK_FRAME_MS) % WALK_CYCLE_COLUMNS.size()];
}

// Jugador con su skin del lobby, mirando hacia su direccion y con la animacion de caminar.
// El dibujo de las capas lo hace PlayerSprite (lo comparte con el mapa general); aca solo se
// decide el tinte, el cuadro de la animacion y donde va.
void CameraRenderer::render_player(const EntityRender& player, const SDL2pp::Rect& camera) {
    // Tinte: dormidos o desmayados en gris; rojo un instante al recibir daño
    SDL_Color tint{255, 255, 255, 255};
    if (player.state == ENTITY_STATE_UNCONSCIOUS || player.state == ENTITY_STATE_SLEEPING)
        tint.r = tint.g = tint.b = 150;
    if (is_damage_flash_active(player)) {
        tint.r = 255;
        tint.g = tint.b = 30;
    }
    const SDL2pp::Rect dst(player.x - camera.x, player.y + SPRITE_DRAW_OFFSET_Y - camera.y,
                           SPRITE_DRAW_WIDTH, SPRITE_DRAW_HEIGHT);
    player_sprite.draw(player.skin, player.direction, dst, tint, walk_frame_column(player));
}

void CameraRenderer::render_player_name(const EntityRender& player, const SDL2pp::Rect& camera) {
    if (!player.name.empty()) {
        const int sprite_x = player.x - camera.x;
        const int sprite_y = player.y + SPRITE_DRAW_OFFSET_Y - camera.y;
        SDL2pp::Texture name(renderer,
                             player_name_font.RenderUTF8_Blended(player.name, PLAYER_NAME_COLOR));
        const int label_width = name.GetWidth() + 2 * PLAYER_NAME_PADDING_X;
        const int label_height = name.GetHeight() + 2 * PLAYER_NAME_PADDING_Y;
        const int label_x = sprite_x + (SPRITE_DRAW_WIDTH - label_width) / 2;
        const int label_y = sprite_y - label_height - PLAYER_NAME_OFFSET_Y;
        renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
        renderer.SetDrawColor(PLAYER_NAME_BACKGROUND.r, PLAYER_NAME_BACKGROUND.g,
                              PLAYER_NAME_BACKGROUND.b, PLAYER_NAME_BACKGROUND.a);
        renderer.FillRect(SDL2pp::Rect(label_x, label_y, label_width, label_height));
        renderer.Copy(name, SDL2pp::NullOpt,
                      SDL2pp::Rect(label_x + PLAYER_NAME_PADDING_X, label_y + PLAYER_NAME_PADDING_Y,
                                   name.GetWidth(), name.GetHeight()));
    }
}

SDL_Color CameraRenderer::calc_enemy_health_bar(const float health_ratio) {
    SDL_Color health_color;
    if (health_ratio > ENEMY_HEALTH_BAR_GREEN_RATIO)
        health_color = ENEMY_HEALTH_BAR_GREEN;
    else if (health_ratio > ENEMY_HEALTH_BAR_YELLOW_RATIO)
        health_color = ENEMY_HEALTH_BAR_YELLOW;
    else if (health_ratio > ENEMY_HEALTH_BAR_ORANGE_RATIO)
        health_color = ENEMY_HEALTH_BAR_ORANGE;
    else
        health_color = ENEMY_HEALTH_BAR_RED;

    return health_color;
}

EnemySprite CameraRenderer::sprite_for_enemy(uint8_t kind) const {
    const std::string enemies = "assets/img/Caverns/Enemies/";
    switch (kind) {
        case MONSTER_ORC:
            return {{enemies + "Orcs/Orc_Idle.png", 6, 100},
                    {enemies + "Orcs/Orc_Walk.png", 8, 100},
                    {enemies + "Orcs/Orc_Hurt.png", 4, 100},
                    42,
                    41,
                    24,
                    17};
        case MONSTER_VAMPIRE_FEMALE:
        case MONSTER_VAMPIRE_MALE:
            return {{enemies + "Vampire/enemies-vampire_idle.png", 6, 32},
                    {enemies + "Vampire/enemies-vampire_movement.png", 8, 32},
                    {enemies + "Vampire/enemies-vampire_take_damage.png", 5, 32},
                    3,
                    9,
                    17,
                    20};
        case MONSTER_SKULL: {
            const EnemyStrip idle{enemies + "Skull/Idle/v2/skull_v2_", 4, 16, true};
            return {idle, idle, idle, 0, 0, 16, 16};
        }
        case MONSTER_SKELETON:
        default:
            return {{enemies + "Skeleton/V1/enemies-skeleton1_idle.png", 6, 32},
                    {enemies + "Skeleton/V1/enemies-skeleton1_movement.png", 10, 32},
                    {enemies + "Skeleton/V1/enemies-skeleton1_take_damage.png", 5, 32},
                    4,
                    13,
                    18,
                    16};
    }
}

int CameraRenderer::max_hp_for_enemy(uint8_t kind) const {
    switch (kind) {
        case MONSTER_ORC:
            return ORC_HP;
        case MONSTER_VAMPIRE_FEMALE:
            return VAMPIRE_FEMALE_HP;
        case MONSTER_VAMPIRE_MALE:
            return VAMPIRE_MALE_HP;
        case MONSTER_SKELETON:
        case MONSTER_SKULL:
        default:
            return SKELETON_SKULL_HP;
    }
}

void CameraRenderer::render_vampire_death(const EntityRender& enemy, const SDL2pp::Rect& camera) {
    auto blood = texture_manager.get_texture(
            "assets/img/Caverns/Enemies/Vampire/enemies-vampire_death.png");
    blood->SetColorMod(255, 255, 255);
    const int draw_size = VAMPIRE_DEATH_FRAME_SIZE * VAMPIRE_DEATH_DRAW_SCALE;
    renderer.Copy(*blood,
                  SDL2pp::Rect(VAMPIRE_DEATH_FRAME_LAST_X, 0, VAMPIRE_DEATH_FRAME_SIZE,
                               VAMPIRE_DEATH_FRAME_SIZE),
                  SDL2pp::Rect(enemy.x - camera.x - (draw_size - 36) / 2,
                               enemy.y - camera.y - (draw_size - 36) / 2, draw_size, draw_size));
    return;
}

void CameraRenderer::render_enemy(const EntityRender& enemy, const SDL2pp::Rect& camera) {
    if ((enemy.kind == MONSTER_VAMPIRE_FEMALE || enemy.kind == MONSTER_VAMPIRE_MALE) &&
        enemy.state == ENTITY_STATE_REVIVING) {
        render_vampire_death(enemy, camera);
        return;
    }

    const EnemySprite sprite = sprite_for_enemy(enemy.kind);
    const bool hurt = is_damage_flash_active(enemy);
    const EnemyStrip& strip = hurt ? sprite.hurt : (is_walking(enemy) ? sprite.move : sprite.idle);
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                    std::chrono::steady_clock::now().time_since_epoch())
                                    .count();
    const int frame = static_cast<int>((elapsed_ms / ENEMY_FRAME_MS) % strip.frames);

    auto textura = texture_manager.get_texture(
            strip.one_file_per_frame ? strip.path + std::to_string(frame + 1) + ".png" :
                                       strip.path);
    const int max_hp = max_hp_for_enemy(enemy.kind);
    const float health_ratio = std::clamp(static_cast<float>(enemy.hp) / max_hp, 0.0f, 1.0f);
    const Uint8 tint = hurt ? 30 : 255;
    textura->SetColorMod(255, tint, tint);

    const int frame_x = strip.one_file_per_frame ? 0 : frame * strip.frame_width;
    SDL2pp::Rect src(frame_x + sprite.x, sprite.y, sprite.width, sprite.height);
    SDL2pp::Rect dst(enemy.x - camera.x, enemy.y - camera.y, sprite.width * ENEMY_DRAW_SCALE,
                     sprite.height * ENEMY_DRAW_SCALE);
    renderer.Copy(*textura, src, dst, 0.0, SDL2pp::NullOpt,
                  enemy.direction == LEFT_MOVEMENT_STR ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);

    if (enemy.kind == MONSTER_SKULL)
        return;

    SDL_Color health_color = calc_enemy_health_bar(health_ratio);

    const int bar_x = dst.x + (dst.w - ENEMY_HEALTH_BAR_WIDTH) / 2;
    const int bar_y = dst.y - ENEMY_HEALTH_BAR_OFFSET - ENEMY_HEALTH_BAR_HEIGHT;
    renderer.SetDrawColor(35, 25, 20, 230);
    renderer.FillRect(SDL2pp::Rect(bar_x, bar_y, ENEMY_HEALTH_BAR_WIDTH, ENEMY_HEALTH_BAR_HEIGHT));
    renderer.SetDrawColor(health_color.r, health_color.g, health_color.b, health_color.a);
    renderer.FillRect(SDL2pp::Rect(bar_x, bar_y,
                                   static_cast<int>(ENEMY_HEALTH_BAR_WIDTH * health_ratio),
                                   ENEMY_HEALTH_BAR_HEIGHT));
}

void CameraRenderer::render_animal(const EntityRender& animal, const SDL2pp::Rect& camera) {
    if (animal.kind != ANIMAL_COW && animal.kind != ANIMAL_CHICKEN)
        return;

    const bool cow = animal.kind == ANIMAL_COW;
    const int frame_size = cow ? COW_FRAME_SIZE : CHICKEN_FRAME_SIZE;
    int row = 0;
    if (cow) {
        if (animal.direction == UP_MOVEMENT_STR)
            row = 2;
        else if (animal.direction == DOWN_MOVEMENT_STR)
            row = 1;
    } else if (animal.direction == RIGHT_MOVEMENT_STR) {
        row = 1;
    }

    auto texture = texture_manager.get_texture(cow ? PATH_COW : PATH_CHICKEN);
    texture->SetColorMod(255, 255, 255);
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                    std::chrono::steady_clock::now().time_since_epoch())
                                    .count();
    const int column = is_walking(animal) ?
                               static_cast<int>((elapsed_ms / ANIMAL_FRAME_MS) % ANIMAL_FRAMES) :
                               0;
    const SDL2pp::Rect source(column * frame_size, row * frame_size, frame_size, frame_size);
    // Crece hacia arriba y a los costados desde la base de siempre, para no moverse de su lugar
    const int base_size = frame_size * ANIMAL_DRAW_SCALE;
    const int draw_size = frame_size * (cow ? COW_DRAW_SCALE : ANIMAL_DRAW_SCALE);
    const SDL2pp::Rect destination(animal.x - camera.x - (draw_size - base_size) / 2,
                                   animal.y - camera.y - (draw_size - base_size), draw_size,
                                   draw_size);
    renderer.Copy(
            *texture, source, destination, 0.0, SDL2pp::NullOpt,
            cow && animal.direction == RIGHT_MOVEMENT_STR ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);

    if (cow && animal.state == ANIMAL_STATE_READY)
        render_milk_bubble(destination);
}

void CameraRenderer::render_milk_bubble(const SDL2pp::Rect& cow) {
    const int inner_size = MILK_BUBBLE_ICON_SIZE + 2 * MILK_BUBBLE_PADDING;
    const int outer_size = inner_size + 2 * MILK_BUBBLE_BORDER;
    const int center_x = cow.x + cow.w / 2;
    const int cow_top = cow.y + COW_SPRITE_TOP_MARGIN * COW_DRAW_SCALE;
    const int tail_top = cow_top - MILK_BUBBLE_GAP - MILK_BUBBLE_TAIL_SIZE;
    const SDL2pp::Rect outer(center_x - outer_size / 2, tail_top - outer_size, outer_size,
                             outer_size);
    const SDL2pp::Rect inner(outer.x + MILK_BUBBLE_BORDER, outer.y + MILK_BUBBLE_BORDER,
                             inner_size, inner_size);

    fill_rounded_rect(outer, MILK_BUBBLE_BORDER_COLOUR);
    for (int row = 0; row < MILK_BUBBLE_TAIL_SIZE; ++row) {
        const int half_width = MILK_BUBBLE_TAIL_SIZE - row;
        renderer.FillRect(SDL2pp::Rect(center_x - half_width, tail_top + row, 2 * half_width, 1));
    }
    fill_rounded_rect(inner, MILK_BUBBLE_FILL_COLOUR);
    for (int row = 0; row < MILK_BUBBLE_TAIL_SIZE - 1; ++row) {
        const int half_width = MILK_BUBBLE_TAIL_SIZE - 1 - row;
        renderer.FillRect(SDL2pp::Rect(center_x - half_width, tail_top - MILK_BUBBLE_BORDER + row,
                                       2 * half_width, 1));
    }

    const ItemTexture milk = texture_manager.get_item_texture(ITEM_MILK);
    milk.texture->SetColorMod(255, 255, 255);
    renderer.Copy(*milk.texture,
                  milk.has_source_rect ? SDL2pp::Optional<SDL2pp::Rect>(milk.source) :
                                         SDL2pp::NullOpt,
                  SDL2pp::Rect(inner.x + MILK_BUBBLE_PADDING, inner.y + MILK_BUBBLE_PADDING,
                               MILK_BUBBLE_ICON_SIZE, MILK_BUBBLE_ICON_SIZE));
}

void CameraRenderer::fill_rounded_rect(const SDL2pp::Rect& rect, const SDL_Color& colour) {
    renderer.SetDrawColor(colour.r, colour.g, colour.b, colour.a);
    renderer.FillRect(SDL2pp::Rect(rect.x + 1, rect.y, rect.w - 2, rect.h));
    renderer.FillRect(SDL2pp::Rect(rect.x, rect.y + 1, rect.w, rect.h - 2));
}

// Items tirados en el piso de la zona, con el mismo sprite que en el inventario.
void CameraRenderer::render_loot(const SDL2pp::Rect& camera) {
    for (const LootDTO& drop: game_state.get_loot()) {
        const ItemTexture item_texture =
                texture_manager.get_item_texture(drop.item_id, drop.quality);
        item_texture.texture->SetColorMod(255, 255, 255);
        renderer.Copy(*item_texture.texture,
                      item_texture.has_source_rect ?
                              SDL2pp::Optional<SDL2pp::Rect>(item_texture.source) :
                              SDL2pp::NullOpt,
                      SDL2pp::Rect(drop.pos_x - camera.x, drop.pos_y - camera.y,
                                   1.3 * LOOT_DRAW_SIZE, LOOT_DRAW_SIZE * 1.3));
    }
}

void CameraRenderer::render_selected_item(const EntityRender& player, const SDL2pp::Rect& camera) {
    const auto inventory = game_state.get_player_inventory(my_id);
    const size_t selected_slot = game_state.get_selected_inventory_slot();
    if (selected_slot >= inventory.size() || inventory[selected_slot].item_id == ITEM_NONE)
        return;
    render_tool_swing(player, inventory[selected_slot].item_id, game_state.get_tool_swing_start(),
                      camera);
}

void CameraRenderer::render_tool_swing(const EntityRender& player, uint16_t item_id,
                                       std::chrono::steady_clock::time_point swing_start,
                                       const SDL2pp::Rect& camera) {
    if (item_id != ITEM_PICKAXE && item_id != ITEM_SHOVEL && item_id != ITEM_SWORD)
        return;

    const ItemTexture item_texture = texture_manager.get_item_texture(item_id);
    const int draw_size = 32;
    const int src_width = item_texture.texture->GetWidth();
    const int src_height = item_texture.texture->GetHeight();

    int pivot_src_x = 2;
    int pivot_src_y = 13;
    if (item_id == ITEM_PICKAXE) {
        pivot_src_x = 2;
        pivot_src_y = 12;
    } else if (item_id == ITEM_SHOVEL) {
        pivot_src_x = 3;
        pivot_src_y = 13;
    }

    const int base_x = player.x - camera.x;
    const int base_y = player.y + SPRITE_DRAW_OFFSET_Y - camera.y;
    int hand_x = base_x + SPRITE_DRAW_WIDTH / 2;
    int hand_y = base_y + 42;
    double base_angle = 55.0;
    if (player.direction == LEFT_MOVEMENT_STR) {
        hand_x = base_x + 8;
        hand_y = base_y + 38;
        base_angle = -55.0;
    } else if (player.direction == RIGHT_MOVEMENT_STR) {
        hand_x = base_x + SPRITE_DRAW_WIDTH - 8;
        hand_y = base_y + 38;
        base_angle = 55.0;
    } else if (player.direction == UP_MOVEMENT_STR) {
        hand_x = base_x + SPRITE_DRAW_WIDTH / 2;
        hand_y = base_y + 30;
        base_angle = -90.0;
    } else if (player.direction == DOWN_MOVEMENT_STR) {
        hand_x = base_x + SPRITE_DRAW_WIDTH / 2;
        hand_y = base_y + 46;
        base_angle = 90.0;
    }

    const float pivot_x = static_cast<float>(pivot_src_x) * draw_size / src_width;
    const float pivot_y = static_cast<float>(pivot_src_y) * draw_size / src_height;
    SDL2pp::Rect dst(static_cast<int>(hand_x - pivot_x), static_cast<int>(hand_y - pivot_y),
                     draw_size, draw_size);

    if (swing_start == std::chrono::steady_clock::time_point{})
        return;
    const auto elapsed = std::chrono::steady_clock::now() - swing_start;
    if (elapsed >= std::chrono::milliseconds(TOOL_SWING_MS))
        return;
    const double progress = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count() /
                            static_cast<double>(TOOL_SWING_MS);
    const double angle = base_angle - 70.0 * std::sin(progress * 3.141592653589793);

    renderer.Copy(*item_texture.texture,
                  item_texture.has_source_rect ?
                          SDL2pp::Optional<SDL2pp::Rect>(item_texture.source) :
                          SDL2pp::NullOpt,
                  dst, angle, SDL2pp::Point(static_cast<int>(pivot_x), static_cast<int>(pivot_y)),
                  SDL_FLIP_NONE);
}

void CameraRenderer::render_flame(const EntityRender& flame, const SDL2pp::Rect& camera) {
    auto texture = texture_manager.get_texture(FLAME_SPRITE_PATH);
    if (flame.kind == FLAME_GREEN)
        texture->SetColorMod(GREEN_FLAME_TINT_RED, 255, GREEN_FLAME_TINT_BLUE);
    else
        texture->SetColorMod(255, 255, 255);
    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                    std::chrono::steady_clock::now().time_since_epoch())
                                    .count();
    const bool flicker = (elapsed_ms / FLAME_FLICKER_MS + flame.id) % 2 == 1;
    const int size = FLAME_DRAW_SIZE + (flicker ? FLAME_PULSE_PX : 0);
    renderer.Copy(
            *texture, SDL2pp::NullOpt,
            SDL2pp::Rect(flame.x - camera.x - size / 2, flame.y - camera.y - size / 2, size, size),
            0.0, SDL2pp::NullOpt, flicker ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void CameraRenderer::render_spikes(const EntityRender& trap, const SDL2pp::Rect& camera) {
    auto texture = texture_manager.get_texture(trap.state == TRAP_ACTIVE ? PATH_SPIKES_ACTIVE :
                                                                           PATH_SPIKES_IDLE);
    texture->SetColorMod(255, 255, 255);
    renderer.Copy(*texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(trap.x - camera.x, trap.y - camera.y, TILE_SIZE, TILE_SIZE));
}

void CameraRenderer::render_flamethrower(const EntityRender& trap, const SDL2pp::Rect& camera) {
    const bool vertical = trap.direction == UP_MOVEMENT_STR || trap.direction == DOWN_MOVEMENT_STR;
    int frame = FLAMETHROWER_IDLE_FRAME;
    if (trap.state == TRAP_ACTIVE) {
        const auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                    std::chrono::steady_clock::now().time_since_epoch())
                                    .count();
        frame = FLAMETHROWER_FIRST_FIRE_FRAME +
                static_cast<int>(now_ms / FLAMETHROWER_FRAME_MS % FLAMETHROWER_FIRE_FRAMES);
    }
    const std::string path =
            std::string(vertical ? PATH_FLAMETHROWER_VERTICAL : PATH_FLAMETHROWER_HORIZONTAL) +
            std::to_string(frame) + ".png";
    auto texture = texture_manager.get_texture(path);
    texture->SetColorMod(255, 255, 255);

    const int length = TILE_SIZE + trap.width;
    SDL2pp::Rect destination = vertical ? SDL2pp::Rect(trap.x, trap.y, TILE_SIZE, length) :
                                          SDL2pp::Rect(trap.x, trap.y, length, TILE_SIZE);
    int flip = SDL_FLIP_NONE;
    if (trap.direction == UP_MOVEMENT_STR) {
        destination.y = trap.y + TILE_SIZE - length;
        flip = SDL_FLIP_VERTICAL;
    } else if (trap.direction == LEFT_MOVEMENT_STR) {
        destination.x = trap.x + TILE_SIZE - length;
        flip = SDL_FLIP_HORIZONTAL;
    }
    destination.x -= camera.x;
    destination.y -= camera.y;
    renderer.Copy(*texture, SDL2pp::NullOpt, destination, 0.0, SDL2pp::NullOpt, flip);
}

void CameraRenderer::render_rock(const EntityRender& rock, const SDL2pp::Rect& camera) {
    int row = 0;
    switch (rock.kind) {
        case MINERAL_SILVER:
            row = 0;
            break;
        case MINERAL_COAL:
            row = 1;
            break;
        case MINERAL_LAPISLAZULI:
            row = 2;
            break;
        case MINERAL_GOLD:
            row = 3;
            break;
        default:
            return;
    }
    const float left = rock.max_hp > 0 ? static_cast<float>(rock.hp) / rock.max_hp : 1.0f;
    const RockFrame& f = FRAMES[left > 2.0f / 3 ? 0 : left > 1.0f / 3 ? 1 : 2];

    auto rock_texture = texture_manager.get_texture(PATH_ORE_ROCKS);
    rock_texture->SetColorMod(255, 255, 255);
    SDL2pp::Rect src(f.x, ORE_FIRST_ROW_Y + row * ORE_ROW_HEIGHT + f.dy, f.w, f.h);
    SDL2pp::Rect dst(rock.x + (TILE_SIZE - f.w) / 2 - camera.x,
                     rock.y + TILE_SIZE - f.h - 2 - camera.y - 5, (f.w) * 1.2, (f.h) * 1.2);
    renderer.Copy(*rock_texture, src, dst);
}

void CameraRenderer::render_camera_filter() {
    const GameTime time = game_state.get_time();
    const int minutes = time.hour * 60 + time.minute;
    int alpha = 0;
    if (minutes < DAY_START_MINUTE || minutes >= NIGHT_START_MINUTE)
        alpha = NIGHT_FILTER_ALPHA;
    else if (minutes >= SUNSET_START_MINUTE)
        alpha = NIGHT_FILTER_ALPHA * (minutes - SUNSET_START_MINUTE) /
                (NIGHT_START_MINUTE - SUNSET_START_MINUTE);
    if (alpha > 0) {
        renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
        renderer.SetDrawColor(NIGHT_FILTER_COLOR.r, NIGHT_FILTER_COLOR.g, NIGHT_FILTER_COLOR.b,
                              static_cast<Uint8>(alpha));
        renderer.FillRect(SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
    }
}

void CameraRenderer::render() {
    float scale_x = 1.0f;
    float scale_y = 1.0f;
    renderer.GetScale(scale_x, scale_y);
    renderer.SetScale(scale_x * CAMERA_ZOOM, scale_y * CAMERA_ZOOM);
    const auto& entities = game_state.get_entities();
    const size_t zone_index = game_state.get_current_zone();
    const Zone* zone =
            zone_index < world_map.zone_count() ? &world_map.get_zone(zone_index) : nullptr;

    SDL2pp::Rect camera(0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT);

    auto it = entities.find(my_id);
    if (it != entities.end()) {
        const EntityRender& mi_pj = it->second;

        int pixel_x = mi_pj.x;
        int pixel_y = mi_pj.y;

        camera.x = pixel_x + (SPRITE_DRAW_WIDTH / 2) - (LOGICAL_WIDTH / 2);
        camera.y = pixel_y + (SPRITE_DRAW_HEIGHT / 2) - (LOGICAL_HEIGHT / 2);

        const int zone_width = zone ? zone->get_cols() * TILE_SIZE : MAP_WIDTH;
        const int zone_height = zone ? zone->get_rows() * TILE_SIZE : MAP_HEIGHT;
        camera.x = std::clamp(camera.x, 0, std::max(0, zone_width - camera.w));
        camera.y = std::clamp(camera.y, 0, std::max(0, zone_height - camera.h));
    }

    if (zone)
        render_background(zone_index, *zone, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_SOIL)
            render_soil(entity, camera);

    if (zone)
        render_map_entities(*zone, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_TRAP && entity.kind == TRAP_SPIKES)
            render_spikes(entity, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_FURNITURE && entity.kind == ITEM_RUG)
            render_furniture(entity, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_BED)
            render_bed(entity, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_FURNITURE && entity.kind != ITEM_RUG)
            render_furniture(entity, camera);

    if (const std::optional<int> selected = game_state.get_selected_furniture()) {
        auto entity = entities.find(*selected);
        if (entity != entities.end())
            render_selection(entity->second, camera);
    }

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_ROCK)
            render_rock(entity, camera);

    for (const auto& [id, entity]: entities) {
        if (entity.type != ENTITY_TYPE_CHEST)
            continue;
        const ItemTexture chest = texture_manager.get_item_texture(ITEM_CHEST);
        chest.texture->SetColorMod(255, 255, 255);
        renderer.Copy(*chest.texture,
                      chest.has_source_rect ? SDL2pp::Optional<SDL2pp::Rect>(chest.source) :
                                              SDL2pp::NullOpt,
                      SDL2pp::Rect(entity.x - camera.x, entity.y - camera.y, TILE_SIZE, TILE_SIZE));
    }

    render_loot(camera);

    std::vector<DepthEntry> by_depth;
    for (const auto& [id, entity]: entities) by_depth.push_back({foot_y(entity), id, &entity});
    std::stable_sort(by_depth.begin(), by_depth.end(),
                     [](const DepthEntry& first, const DepthEntry& second) {
                         return first.foot < second.foot;
                     });

    for (const DepthEntry& entry: by_depth) {
        const int id = entry.id;
        const EntityRender& entity = *entry.entity;
        if (entity.type == ENTITY_TYPE_PLAYER) {
            render_player(entity, camera);
            if (id == my_id)
                render_selected_item(entity, camera);
            else
                render_tool_swing(entity, entity.held_tool, entity.tool_swing_start, camera);
        } else if (entity.type == ENTITY_TYPE_MONSTER) {
            render_enemy(entity, camera);
        } else if (entity.type == ENTITY_TYPE_ANIMAL) {
            render_animal(entity, camera);
        } else if (entity.type == ENTITY_TYPE_FLAME) {
            render_flame(entity, camera);
        } else if (entity.type == ENTITY_TYPE_NPC) {
            // texture_path_for_entity elige por id: solo vale para los NPC (ids 0 a 3)
            auto textura = texture_manager.get_texture(texture_path_for_entity(entity));
            render_pj(entity, *textura, camera);
        }
    }

    // Arboles y techos que tienen a alguien detras se dibujan de nuevo, encima de los personajes.
    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_TRAP && entity.kind == TRAP_FLAMETHROWER)
            render_flamethrower(entity, camera);

    if (zone)
        render_entities_in_front(*zone, entities, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_PLAYER)
            render_player_name(entity, camera);

    renderer.SetScale(scale_x, scale_y);
    render_camera_filter();
}
