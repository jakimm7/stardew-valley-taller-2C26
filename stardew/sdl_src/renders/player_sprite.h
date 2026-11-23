//
// Created by lorenzopuchetta on 22/11/26.
//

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

    const std::vector<ColorSwap>& sleeves_for(uint16_t shirt);

public:
    PlayerSprite(SDL2pp::Renderer& renderer, TextureManager& texture_manager);

    // `dst`: donde va el cuadro de 16x32 del jugador (se escala a ese tamaño).
    // `tint`: color que multiplica el sprite (blanco = sin cambios).
    // `walk_column`: cuadro de la animacion de caminar (0 = quieto).
    void draw(const std::vector<SkinLayerDTO>& skin, const std::string& direction,
              const SDL2pp::Rect& dst, SDL_Color tint, int walk_column = 0);
};


#endif  // STARDEW_VALLEY_PLAYER_SPRITE_H
