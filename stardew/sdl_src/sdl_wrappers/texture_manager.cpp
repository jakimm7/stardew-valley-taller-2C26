#include "texture_manager.h"

#include <SDL2/SDL_image.h>

TextureManager::TextureManager(SDL2pp::Renderer& renderer)
    : renderer(renderer) {};

std::shared_ptr<SDL2pp::Texture> TextureManager::get_texture(
    const std::string& path) {
  auto it = textures.find(path);
  if (it != textures.end()) {
    return it->second;
  }
  SDL_Texture* textura_pura = IMG_LoadTexture(renderer.Get(), path.c_str());

  // 2. Se la pasamos a SDL2pp usando el constructor que SÍ existe
  auto nueva_textura = std::make_shared<SDL2pp::Texture>(textura_pura);

  // auto nueva_textura = std::make_shared<SDL2pp::Texture>(renderer, path);
  textures[path] = nueva_textura;
  return nueva_textura;
}
