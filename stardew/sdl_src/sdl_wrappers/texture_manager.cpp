#include "texture_manager.h"

#include <SDL2/SDL_image.h>

TextureManager::TextureManager(SDL2pp::Renderer& renderer): renderer(renderer) {}

std::shared_ptr<SDL2pp::Texture> TextureManager::get_texture(const std::string& path) {
    auto it = textures.find(path);
    if (it != textures.end()) {
        return it->second;
    }

    auto surface = std::make_shared<SDL2pp::Surface>(IMG_Load(path.c_str()));
    auto nueva_textura = std::make_shared<SDL2pp::Texture>(renderer, *surface);

    textures[path] = nueva_textura;
    return nueva_textura;
}
