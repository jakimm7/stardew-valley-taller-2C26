#include "player_sprite.h"

#include <array>
#include <cmath>

#include <SDL2/SDL_image.h>  // Se usa SDL2 para cargar imagenes con formato png

#include "../../common_src/protocol_constants.h"
#include "../../common_src/skin_catalog.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;
using namespace SkinCatalog;

PlayerSprite::PlayerSprite(SDL2pp::Renderer& renderer, TextureManager& texture_manager):
        renderer(renderer), texture_manager(texture_manager) {}


SDL_Color PlayerSprite::mix(const uint8_t layer[3], SDL_Color tint) {
    return SDL_Color{static_cast<Uint8>(layer[0] * tint.r / 255),
                     static_cast<Uint8>(layer[1] * tint.g / 255),
                     static_cast<Uint8>(layer[2] * tint.b / 255), 255};
}

const std::vector<ColorSwap>& PlayerSprite::sleeves_for(uint16_t shirt) {
    auto it = sleeve_swaps.find(shirt);
    if (it != sleeve_swaps.end())
        return it->second;

    if (!shirts) {
        SDL2pp::Surface loaded(IMG_Load(SKIN_SHIRTS_PATH));
        shirts = std::make_unique<SDL2pp::Surface>(loaded.Convert(SDL_PIXELFORMAT_RGBA32));
    }

    const int sx = (shirt % SHIRT_COLS) * 8;
    const int sy = (shirt / SHIRT_COLS) * SHIRT_BLOCK_H;
    std::vector<ColorSwap> swaps;
    SDL2pp::Surface::LockHandle lock = shirts->Lock();
    const auto* pixels = static_cast<const uint32_t*>(lock.GetPixels());
    const int per_row = lock.GetPitch() / static_cast<int>(sizeof(uint32_t));
    for (int k = 0; k < 3; ++k) {
        const int y = sy + SLEEVE_FIRST_ROW + k;
        if (sx >= shirts->GetWidth() || y >= shirts->GetHeight())
            break;
        uint8_t r, g, b, alpha;
        SDL_GetRGBA(pixels[y * per_row + sx], &lock.GetFormat(), &r, &g, &b, &alpha);
        const uint8_t* from = SLEEVE_COLORS[k];
        swaps.push_back(ColorSwap{Rgb{from[0], from[1], from[2]}, Rgb{r, g, b}});
    }
    return sleeve_swaps.emplace(shirt, std::move(swaps)).first->second;
}

void PlayerSprite::draw_skin(auto draw_layer, auto sheet, SDL_Color tint, bool left, int body_x,
                             int body_y) {
    draw_layer(sheet(FARMER_BASE_PATH), SDL2pp::Rect(body_x, body_y, 16, 32), 0, 0, left, tint);
}

void PlayerSprite::draw_pants(auto draw_layer, auto sheet, auto pants, int frame_x, int row3,
                              bool left, SDL_Color tint) {
    draw_layer(sheet(SKIN_PANTS_PATH),
               SDL2pp::Rect((pants.index % PANTS_COLS) * PANTS_BLOCK_W + frame_x,
                            (pants.index / PANTS_COLS) * PANTS_BLOCK_H + row3 * SPRITE_FRAME_HEIGHT,
                            16, 32),
               0, 0, left, pants.tintable ? mix(PANTS_COLOR, tint) : tint);
}

void PlayerSprite::draw_shirt(auto draw_layer, auto sheet, const uint16_t shirt, const int row4,
                              const int dy, const int head_y, SDL_Color tint) {
    draw_layer(sheet(SKIN_SHIRTS_PATH),
               SDL2pp::Rect((shirt % SHIRT_COLS) * 8,
                            (shirt / SHIRT_COLS) * SHIRT_BLOCK_H + row4 * 8, 8, 8),
               SHIRT_X, SHIRT_Y + dy + head_y, false, tint);
}

void PlayerSprite::draw_arms(auto draw_layer, const int body_x, const uint16_t shirt,
                             const int body_y, bool left, SDL_Color tint) {
    draw_layer(*texture_manager.get_recolored_texture(FARMER_BASE_PATH, sleeves_for(shirt)),
               SDL2pp::Rect(body_x + ARMS_DX, body_y, 16, 32), 0, 0, left, tint);
}

void PlayerSprite::draw_accesory(auto draw_layer, auto sheet, const bool up, auto ids,
                                 const bool side, SDL_Color tint, const int dy, const int head_y,
                                 const bool left) {
    if (ids[LAYER_ACCESSORY] > 0 && !up) {
        const uint16_t accessory = SkinRules::pick(ACCESSORIES, ids[LAYER_ACCESSORY] - 1);
        draw_layer(sheet(SKIN_ACCESSORIES_PATH),
                   SDL2pp::Rect((accessory % ACCESSORY_COLS) * 16,
                                (accessory / ACCESSORY_COLS) * ACCESSORY_BLOCK_H + (side ? 16 : 0),
                                16, 16),
                   0, ACCESSORY_Y + dy + head_y, left,
                   SkinRules::accessory_uses_hair_color(accessory) ? mix(HAIR_COLOR, tint) : tint);
    }
}

void PlayerSprite::draw_hair(auto draw_layer, auto sheet, const uint16_t hair, const int row3,
                             const int dy, const int head_y, const bool left, SDL_Color tint) {
    draw_layer(sheet(SKIN_HAIR_PATH),
               SDL2pp::Rect((hair % HAIR_COLS) * 16,
                            (hair / HAIR_COLS) * HAIR_BLOCK_H + row3 * SPRITE_FRAME_HEIGHT, 16, 32),
               0, dy + head_y, left, mix(HAIR_COLOR, tint));
}

void PlayerSprite::draw_hat(auto draw_layer, auto sheet, auto ids, const int row4, const int dy,
                            const int head_y, SDL_Color tint) {
    if (ids[LAYER_HAT] > 0) {
        const uint16_t hat = SkinRules::pick(HATS, ids[LAYER_HAT] - 1);
        draw_layer(sheet(SKIN_HATS_PATH),
                   SDL2pp::Rect((hat % HAT_COLS) * 20, (hat / HAT_COLS) * HAT_BLOCK_H + row4 * 20,
                                20, 20),
                   HAT_X, HAT_Y + dy + head_y, false, tint);
    }
}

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

    // Dibuja una capa: `offset` es donde va dentro del cuadro de 16x32
    auto draw_layer = [&](SDL2pp::Texture& texture, const SDL2pp::Rect& src, int offset_x,
                          int offset_y, bool mirror, SDL_Color color) {
        texture.SetColorMod(color.r, color.g, color.b);
        const int x = mirror ? SPRITE_SOURCE_WIDTH - offset_x - src.w : offset_x;
        SDL2pp::Rect layer_dst(dst.x + static_cast<int>(std::lround(x * scale_x)),
                               dst.y + static_cast<int>(std::lround(offset_y * scale_y)),
                               static_cast<int>(std::lround(src.w * scale_x)),
                               static_cast<int>(std::lround(src.h * scale_y)));
        renderer.Copy(texture, src, layer_dst, 0.0, SDL2pp::NullOpt,
                      mirror ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    };
    auto sheet = [&](const char* path) -> SDL2pp::Texture& {
        return *texture_manager.get_texture(path);
    };

    // Cada numero de capa es una posicion en el catalogo (igual que en el lobby)
    const BodyOption& body = SkinRules::pick(BODIES, ids[LAYER_BODY]);
    const PantsOption& pants = SkinRules::pick(PANTS, ids[LAYER_PANTS]);
    const uint16_t shirt = SkinRules::pick(SHIRTS, ids[LAYER_SHIRT]);
    const uint16_t hair = SkinRules::pick(HAIRS, ids[LAYER_HAIR]);
    const int dy = body.female ?
                           FEMALE_DY :
                           MALE_DY;  // en la mujer, de la remera para arriba va 1 px mas abajo

    // Animacion de caminar: el cuerpo y el pantalon toman otra columna de la hoja, y la cabeza
    // (remera, accesorio, pelo y sombrero) baja un pixel en los pasos.
    const int frame_x = walk_column * SPRITE_SOURCE_WIDTH;
    const int head_y = WALK_HEAD_OFFSET_Y[walk_column];
    const int body_x = body.x + frame_x;
    const int body_y = body.y + row3 * SPRITE_FRAME_HEIGHT;

    // 1. Cuerpo (tono de piel)
    draw_skin(draw_layer, sheet, tint, left, body_x, body_y);

    // 2. Pantalon (algunos se tiñen)
    draw_pants(draw_layer, sheet, pants, frame_x, row3, left, tint);

    // 3. Remera (tiene su propia fila para la izquierda)
    draw_shirt(draw_layer, sheet, shirt, row4, dy, head_y, tint);

    // 4. Brazos (arriba de la remera), con las mangas del color de la remera
    draw_arms(draw_layer, body_x, shirt, body_y, left, tint);

    // 5. Accesorio (0 = ninguno; de espaldas no se ve). Algunos van del color del pelo
    draw_accesory(draw_layer, sheet, up, ids, side, tint, dy, head_y, left);

    // 6. Pelo (la hoja es gris: se tiñe)
    draw_hair(draw_layer, sheet, hair, row3, dy, head_y, left, tint);

    // 7. Sombrero (0 = ninguno; mide 20x20 y sobresale de la cabeza)
    draw_hat(draw_layer, sheet, ids, row4, dy, head_y, tint);
}
