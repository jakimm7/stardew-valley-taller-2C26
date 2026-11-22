#ifndef TEXTURE_MANAGER_H
#define TEXTURE_MANAGER_H

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../../common_src/catalog_types.h"

struct ItemTexture {
    std::shared_ptr<SDL2pp::Texture> texture;
    SDL2pp::Rect source;
    bool has_source_rect;
};

class TextureManager {
private:
    SDL2pp::Renderer& renderer;
    std::unordered_map<std::string, std::shared_ptr<SDL2pp::Texture>> textures;

public:
    explicit TextureManager(SDL2pp::Renderer& renderer);

    std::shared_ptr<SDL2pp::Texture> get_texture(const std::string& path);
    // La hoja con los colores `swaps` reemplazados (como el recolor del editor). Se guarda en cache.
    std::shared_ptr<SDL2pp::Texture> get_recolored_texture(const std::string& path,
                                                           const std::vector<ColorSwap>& swaps);
    // La calidad solo cambia el sprite de las cosechas (columnas de la hoja, de peor a mejor).
    ItemTexture get_item_texture(uint16_t item_id, uint8_t quality = 0);
};

#endif
