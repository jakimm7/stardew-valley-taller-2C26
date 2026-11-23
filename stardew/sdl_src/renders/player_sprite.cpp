//
// Created by lorenzopuchetta on 22/11/26.
//

#include "player_sprite.h"

#include <array>
#include <cmath>
#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

PlayerSprite::PlayerSprite(SDL2pp::Renderer& renderer, TextureManager& texture_manager): renderer(renderer), texture_manager(texture_manager){}


void PlayerSprite::draw(const std::vector<SkinLayerDTO>& skin, const std::string& direction,
                        const SDL2pp::Rect& dst, SDL_Color tint, int walk_column) {
    std::array<uint16_t, SKIN_LAYER_COUNT> ids{};
    for (const SkinLayerDTO& layer: skin)
        if (layer.layer_id < SKIN_LAYER_COUNT)
            ids[layer.layer_id] = layer.custo_id;

    const bool up = direction == UP_MOVEMENT_STR;
    const bool left = direction == LEFT_MOVEMENT_STR;
    const bool side = left || direction == RIGHT_MOVEMENT_STR;
    // Filas segun la capa: las de 3 direcciones (abajo, derecha, arriba) y las de 4 (+ izquierda)
    const int row3 = up ? 2 : (side ? 1 : 0);
    const int row4 = up ? 3 : (left ? 2 : (side ? 1 : 0));

    const double scale_x = static_cast<double>(dst.w) / SPRITE_SOURCE_WIDTH;
    const double scale_y = static_cast<double>(dst.h) / SPRITE_SOURCE_HEIGHT;

    auto draw_layer = [&](const char* path, const SDL2pp::Rect& src, int offset_x, int offset_y,
                          bool mirror) {
        auto texture = texture_manager.get_texture(path);
        texture->SetColorMod(tint.r, tint.g, tint.b);
        const int x = mirror ? SPRITE_SOURCE_WIDTH - offset_x - src.w : offset_x;
        SDL2pp::Rect layer_dst(dst.x + static_cast<int>(std::lround(x * scale_x)),
                               dst.y + static_cast<int>(std::lround(offset_y * scale_y)),
                               static_cast<int>(std::lround(src.w * scale_x)),
                               static_cast<int>(std::lround(src.h * scale_y)));
        renderer.Copy(*texture, src, layer_dst, 0.0, SDL2pp::NullOpt,
                      mirror ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    };

    // Animacion de caminar: el cuerpo y el pantalon toman otra columna de la hoja, y la cabeza
    // (remera, accesorio, pelo y sombrero) baja un pixel en los pasos.
    const int frame_x = walk_column * SPRITE_SOURCE_WIDTH;
    const int head_y = WALK_HEAD_OFFSET_Y[walk_column];

    // 1. Cuerpo (tono de piel)
    const int body = ids[LAYER_BODY] % 8;
    const int body_x = (body % SKIN_BODY_COLS) * SKIN_BODY_BLOCK_W + frame_x;
    const int body_y = (body / SKIN_BODY_COLS) * SKIN_BODY_BLOCK_H + row3 * SPRITE_FRAME_HEIGHT;
    draw_layer(FARMER_BASE_PATH, SDL2pp::Rect(body_x, body_y, 16, 32), 0, 0, left);

    // 2. Pantalon
    const int pants = ids[LAYER_PANTS];
    draw_layer(SKIN_PANTS_PATH,
               SDL2pp::Rect((pants % SKIN_PANTS_COLS) * SKIN_PANTS_BLOCK_W + frame_x,
                            (pants / SKIN_PANTS_COLS) * SKIN_PANTS_BLOCK_H + row3 * 32, 16, 32),
               0, 0, left);

    // 3. Remera (tiene su propia fila para la izquierda)
    const int shirt = ids[LAYER_SHIRT];
    draw_layer(SKIN_SHIRTS_PATH,
               SDL2pp::Rect((shirt % SKIN_SHIRT_COLS) * 8,
                            (shirt / SKIN_SHIRT_COLS) * 32 + row4 * 8, 8, 8),
               4, 15 + head_y, false);

    // 4. Brazos (van arriba de la remera)
    draw_layer(FARMER_BASE_PATH, SDL2pp::Rect(body_x + FARMER_ARMS_OFFSET_X, body_y, 16, 32), 0, 0,
               left);

    // 5. Accesorio (0 = ninguno; de espaldas no se ve)
    if (ids[LAYER_ACCESSORY] > 0 && !up) {
        const int accessory = ids[LAYER_ACCESSORY] - 1;
        draw_layer(SKIN_ACCESSORIES_PATH,
                   SDL2pp::Rect((accessory % SKIN_ACCESSORY_COLS) * 16,
                                (accessory / SKIN_ACCESSORY_COLS) * 32 + (side ? 16 : 0), 16, 16),
                   0, 2 + head_y, left);
    }

    // 6. Pelo
    const int hair = ids[LAYER_HAIR];
    draw_layer(SKIN_HAIR_PATH,
               SDL2pp::Rect((hair % SKIN_HAIR_COLS) * 16, (hair / SKIN_HAIR_COLS) * 96 + row3 * 32,
                            16, 32),
               0, head_y, left);

    // 7. Sombrero (0 = ninguno; mide 20x20, sobresale 2 px a cada lado y va 8 px arriba
    //    para no tapar los ojos)
    if (ids[LAYER_HAT] > 0) {
        const int hat = ids[LAYER_HAT] - 1;
        draw_layer(SKIN_HATS_PATH,
                   SDL2pp::Rect((hat % SKIN_HAT_COLS) * 20, (hat / SKIN_HAT_COLS) * 80 + row4 * 20,
                                20, 20),
                   -2, -8 + head_y, false);
    }
}
