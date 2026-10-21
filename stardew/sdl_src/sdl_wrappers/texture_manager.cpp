#include "texture_manager.h"

TextureManager::TextureManager(SDL2pp::Renderer& renderer)
    : renderer(renderer) {};

std::shared_ptr<SDL2pp::Texture> TextureManager::get_texture(
    const std::string& path) {
  auto it = textures.find(path);
  if (it != textures.end()) {
    return it->second;
  }

  auto nueva_textura = std::make_shared<SDL2pp::Texture>(renderer, path);
  textures[path] = nueva_textura;
  return nueva_textura;
}
