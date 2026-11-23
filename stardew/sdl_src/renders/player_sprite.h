//
// Created by lorenzopuchetta on 22/11/26.
//

#ifndef STARDEW_VALLEY_PLAYER_SPRITE_H
#define STARDEW_VALLEY_PLAYER_SPRITE_H

#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/dtos.h"
#include "../sdl_wrappers/texture_manager.h"

class PlayerSprite {
private:
    SDL2pp::Renderer& renderer;
    TextureManager& texture_manager;

public:
    PlayerSprite(SDL2pp::Renderer& renderer, TextureManager& texture_manager);

    // `dst`: donde va el cuadro de 16x32 del jugador (se escala a ese tamaño).
    // `tint`: color que multiplica el sprite (blanco = sin cambios).
    // `walk_column`: cuadro de la animacion de caminar (0 = quieto).
    void draw(const std::vector<SkinLayerDTO>& skin, const std::string& direction,
              const SDL2pp::Rect& dst, SDL_Color tint, int walk_column = 0);

};


#endif //STARDEW_VALLEY_PLAYER_SPRITE_H
