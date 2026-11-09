#include "camera_renderer.h"

#include "../../common_src/map_constants.h"
#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"
using namespace MapConstants;
using namespace Protocol_constants;
using namespace SDL_Constants;

CameraRenderer::CameraRenderer(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                               GameState& game_state, int id):
        renderer(renderer), texture_manager(texture_manager), game_state(game_state), my_id(id) {
    texture_manager.get_texture(BACKGROUND_PATH);
    texture_manager.get_texture(CLINT_PATH);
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
    auto textura = texture_manager.get_texture(FURNITURE_PATH);
    textura->SetColorMod(255, 255, 255);
    SDL2pp::Rect src_rect(BED_SRC_X, BED_SRC_Y, BED_SRC_W, BED_SRC_H);
    SDL2pp::Rect dst_rect(bed.x - camera.x, bed.y - camera.y, bed.width, bed.height);
    renderer.Copy(*textura, src_rect, dst_rect);
}

void CameraRenderer::render_soil(const EntityRender& soil, const SDL2pp::Rect& camera) {
    const int x = soil.x - camera.x;
    const int y = soil.y - camera.y;
    renderer.SetDrawColor(SOIL_COLOR_R, SOIL_COLOR_G, SOIL_COLOR_B);
    renderer.FillRect(SDL2pp::Rect(x, y, TILE_SIZE, TILE_SIZE));

    if (soil.kind != ITEM_NONE)  // hay una semilla plantada
        render_crop(soil, x, y);
}

// Provisorio hasta tener sprites: un cuadrado del color del cultivo, chico mientras crece
// y grande cuando esta listo para cosechar.
void CameraRenderer::render_crop(const EntityRender& soil, int x, int y) {
    const SDL_Color color = crop_color(soil.kind);
    const int size = soil.state == CROP_STATE_MATURE ? CROP_MATURE_SIZE : CROP_GROWING_SIZE;
    const int offset = (TILE_SIZE - size) / 2;  // centrado en la baldosa
    renderer.SetDrawColor(color.r, color.g, color.b, 255);
    renderer.FillRect(SDL2pp::Rect(x + offset, y + offset, size, size));
}

SDL_Color CameraRenderer::crop_color(uint8_t seed) const {
    switch (seed) {
        case ITEM_STRAWBERRY_SEED:
            return {200, 40, 60, 255};  // rojo
        case ITEM_SPRING_ONION_SEED:
            return {140, 210, 90, 255};  // verde claro
        case ITEM_POTATO_SEED:
            return {200, 170, 90, 255};  // marron claro
        case ITEM_PUMPKIN_SEED:
            return {240, 140, 30, 255};  // naranja
        default:
            return {60, 160, 60, 255};  // verde generico
    }
}

void CameraRenderer::set_color_by_id(int id, SDL2pp::Texture& texture) const {
    if (id != my_id) {
        texture.SetColorMod(255, 100, 100);
    } else {
        texture.SetColorMod(255, 255, 255);
    }
}

void CameraRenderer::render_background(SDL2pp::Renderer& renderer, TextureManager& texture_manager,
                                       const SDL2pp::Rect& camera) const {
    auto background = texture_manager.get_texture(BACKGROUND_PATH);

    renderer.Copy(*background, camera, SDL2pp::Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT));
}

void CameraRenderer::render_pj(EntityRender entity, int id, SDL2pp::Texture& textura,
                               const SDL2pp::Rect& camera) {
    int direction_row = render_direction(entity.direction);

    SDL2pp::Rect src_rect(SPRITE_SOURCE_X, direction_row * SPRITE_FRAME_HEIGHT, SPRITE_SOURCE_WIDTH,
                          SPRITE_SOURCE_HEIGHT);

    SDL2pp::Rect dst_rect((entity.x) - camera.x, ((entity.y) + SPRITE_DRAW_OFFSET_Y) - camera.y,
                          SPRITE_DRAW_WIDTH, SPRITE_DRAW_HEIGHT);

    if (entity.type == ENTITY_TYPE_NPC) {
        textura.SetColorMod(255, 255, 255);
    } else if (entity.type == ENTITY_TYPE_MONSTER) {
        textura.SetColorMod(255, 255, 255);
    } else {
        set_color_by_id(id, textura);
    }
    if (entity.state == ENTITY_STATE_UNCONSCIOUS || entity.state == ENTITY_STATE_SLEEPING) {
        textura.SetColorMod(150, 150, 150);
    }
    renderer.Copy(textura, src_rect, dst_rect);
}

void CameraRenderer::render_selected_item(const EntityRender& player, const SDL2pp::Rect& camera) {
    const auto inventory = game_state.get_player_inventory(my_id);
    const size_t selected_slot = game_state.get_selected_inventory_slot();
    if (selected_slot >= inventory.size() || inventory[selected_slot].item_id == ITEM_NONE)
        return;

    const uint16_t item_id = inventory[selected_slot].item_id;
    if (item_id < ITEM_PICKAXE || item_id > ITEM_SWORD)
        return;

    auto item_texture = texture_manager.get_texture("assets/img/Tools/item_" +
                                                    std::to_string(item_id) + ".png");
    renderer.Copy(*item_texture, SDL2pp::NullOpt,
                  SDL2pp::Rect(player.x - camera.x + SPRITE_DRAW_WIDTH / 2,
                               player.y - camera.y + SPRITE_DRAW_HEIGHT / 2, 25, 25));
}

void CameraRenderer::render() {
    renderer.SetScale(CAMERA_ZOOM, CAMERA_ZOOM);
    auto entities = game_state.get_copy();

    SDL2pp::Rect camera(0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT);

    auto it = entities.find(my_id);
    if (it != entities.end()) {
        const EntityRender& mi_pj = it->second;

        int pixel_x = mi_pj.x;
        int pixel_y = mi_pj.y;

        camera.x = pixel_x + (SPRITE_DRAW_WIDTH / 2) - (LOGICAL_WIDTH / 2);
        camera.y = pixel_y + (SPRITE_DRAW_HEIGHT / 2) - (LOGICAL_HEIGHT / 2);

        if (camera.x < 0)
            camera.x = 0;
        if (camera.y < 0)
            camera.y = 0;
        if (camera.x > MAP_WIDTH - camera.w)
            camera.x = MAP_WIDTH - camera.w;
        if (camera.y > MAP_HEIGHT - camera.h)
            camera.y = MAP_HEIGHT - camera.h;
    }

    render_background(renderer, texture_manager, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_SOIL)
            render_soil(entity, camera);

    for (const auto& [id, entity]: entities)
        if (entity.type == ENTITY_TYPE_BED)
            render_bed(entity, camera);

    for (const auto& [id, entity]: entities) {
        if (entity.type == ENTITY_TYPE_BED || entity.type == ENTITY_TYPE_SOIL)
            continue;
        auto textura = texture_manager.get_texture(texture_path_for_entity(entity));
        render_pj(entity, id, *textura, camera);
        if (id == my_id)
            render_selected_item(entity, camera);
    }


    renderer.SetScale(CAMERA_ZOOM_BASE, CAMERA_ZOOM_BASE);
}
