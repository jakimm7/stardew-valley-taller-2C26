#ifndef STARDEW_VALLEY_PLAYER_SPRITE_H
#define STARDEW_VALLEY_PLAYER_SPRITE_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/catalog_types.h"
#include "../../common_src/dtos.h"
#include "../sdl_wrappers/texture_manager.h"

class PlayerSprite {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;
    std::unique_ptr<SDL2pp::Surface>
            shirts;  // la hoja de remeras, para leer el color de las mangas
    std::unordered_map<uint16_t, std::vector<ColorSwap>> sleeve_swaps;  // por remera, ya calculados

    SDL_Color mix(const uint8_t layer[3], SDL_Color tint);
    const std::vector<ColorSwap>& sleeves_for(uint16_t shirt);

    void draw_skin(auto draw_layer, auto sheet, SDL_Color tint, bool left, int body_x, int body_y);
    void draw_pants(auto draw_layer, auto sheet, auto pants, int frame_x, int row3, bool left,
                    SDL_Color tint);
    void draw_shirt(auto draw_layer, auto sheet, const uint16_t shirt, const int row4, const int dy,
                    const int head_y, SDL_Color tint);
    void draw_arms(auto draw_layer, const int body_x, const uint16_t shirt, const int body_y,
                   bool left, SDL_Color tint);
    void draw_accesory(auto draw_layer, auto sheet, const bool up, auto ids, const bool side,
                       SDL_Color tint, const int dy, const int head_y, const bool left);
    void draw_hair(auto draw_layer, auto sheet, const uint16_t hair, const int row3, const int dy,
                   const int head_y, const bool left, SDL_Color tint);
    void draw_hat(auto draw_layer, auto sheet, auto ids, const int row4, const int dy,
                  const int head_y, SDL_Color tint);

public:
    PlayerSprite(SDL2pp::Renderer& renderer, TextureManager& texture_manager);

    void draw(const std::vector<SkinLayerDTO>& skin, const std::string& direction,
              const SDL2pp::Rect& dst, SDL_Color tint, int walk_column = 0);
};


#endif  // STARDEW_VALLEY_PLAYER_SPRITE_H
