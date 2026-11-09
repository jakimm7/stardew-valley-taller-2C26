#include "texture_manager.h"

#include <iostream>

#include <SDL2/SDL_image.h>

namespace {
constexpr int MISSING_TEXTURE_SIZE = 16;
}  // namespace

TextureManager::TextureManager(SDL2pp::Renderer& renderer): renderer(renderer) {}

std::shared_ptr<SDL2pp::Texture> TextureManager::get_texture(const std::string& path) {
    auto it = textures.find(path);
    if (it != textures.end()) {
        return it->second;
    }

    SDL_Surface* loaded = IMG_Load(path.c_str());
    if (loaded == nullptr) {
        // Sin esto, SDL2pp::Surface aborta con un assert. Se usa un cuadrado magenta en su lugar
        // (se guarda en el cache, asi el aviso sale una sola vez por imagen).
        std::cerr << "No se encontro la imagen " << path << ": se dibuja un reemplazo\n";
        SDL2pp::Surface placeholder(0, MISSING_TEXTURE_SIZE, MISSING_TEXTURE_SIZE, 32, 0x00FF0000,
                                    0x0000FF00, 0x000000FF, 0xFF000000);
        placeholder.FillRect(SDL2pp::NullOpt, SDL_MapRGBA(placeholder.Get()->format, 255, 0, 255, 255));
        auto replacement = std::make_shared<SDL2pp::Texture>(renderer, placeholder);
        textures[path] = replacement;
        return replacement;
    }

    auto surface = std::make_shared<SDL2pp::Surface>(loaded);
    auto nueva_textura = std::make_shared<SDL2pp::Texture>(renderer, *surface);

    textures[path] = nueva_textura;
    return nueva_textura;
}
