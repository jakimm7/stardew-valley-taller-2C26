#include "texture_manager.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

#include <SDL2/SDL_image.h>

#include "../../common_src/protocol_constants.h"
#include "../sdl_constants.h"

using namespace Protocol_constants;
using namespace SDL_Constants;

TextureManager::TextureManager(SDL2pp::Renderer& renderer): renderer(renderer) {
    get_texture(PAPER_PATH);
    get_texture(CLINT_PATH);
    get_texture(PIERRE_PATH);
    get_texture(ROBIN_PATH);
    get_texture(MARNIE_PATH);
    get_texture(FURNITURE_PATH);
    get_texture(SOIL_WET_PATH);
    get_texture(SOIL_DRY_PATH);
    get_texture(PATH_CROPS);
    get_texture(PATH_ALERT_ICON);
    get_texture(VAMPIRE_DEATH_PATH);
    get_texture(PATH_COW);
    get_texture(PATH_CHICKEN);
    get_texture(FLAME_SPRITE_PATH);
    get_texture(PATH_SPIKES_ACTIVE);
    get_texture(PATH_SPIKES_IDLE);
    get_texture(PATH_ORE_ROCKS);
    get_texture(PAPER_PATH);
    get_texture(CHEST_INVENTORY);
    get_texture(INVENTORY_BAR);
    get_texture(BARS);
    get_texture(EMPTY_BARS);
    get_texture(CLOCK_HAND);
    get_texture(CLOCK);
}

ItemTexture TextureManager::get_item_texture(uint16_t item_id, uint8_t quality) {

    std::string path;
    SDL2pp::Rect source;
    bool has_source_rect = false;

    switch (item_id) {
        // Obtener tool
        case ITEM_PICKAXE:
        case ITEM_WATERING_CAN:
        case ITEM_SHOVEL:
        case ITEM_SWORD:
            path = PATH_TOOL + std::to_string(item_id) + ".png";
            break;

        // Obtener cama
        case ITEM_BED:
            path = PATH_BED;
            source = SDL2pp::Rect(BED_SRC_X, BED_SRC_Y, BED_SRC_W, BED_SRC_H);
            has_source_rect = true;
            break;

        // Obtener mueble de decoracion
        case ITEM_TABLE:
        case ITEM_CHAIR:
        case ITEM_LAMP:
        case ITEM_PLANT:
        case ITEM_RUG:
        case ITEM_SOFA:
        case ITEM_BOOKSHELF:
        case ITEM_ARMCHAIR: {
            const int* src = item_id == ITEM_TABLE     ? TABLE_SRC :
                             item_id == ITEM_CHAIR     ? CHAIR_SRC :
                             item_id == ITEM_LAMP      ? LAMP_SRC :
                             item_id == ITEM_PLANT     ? PLANT_SRC :
                             item_id == ITEM_SOFA      ? SOFA_SRC :
                             item_id == ITEM_BOOKSHELF ? BOOKSHELF_SRC :
                             item_id == ITEM_ARMCHAIR  ? ARMCHAIR_SRC :
                                                         RUG_SRC;
            path = FURNITURE_PATH;
            source = SDL2pp::Rect(src[0], src[1], src[2], src[3]);
            has_source_rect = true;
            break;
        }

        // Obtener cofre
        case ITEM_CHEST:
            path = PATH_CHEST;
            source = SDL2pp::Rect(8, 3, 16, 14);
            has_source_rect = true;
            break;

        // Obtener semilla
        case ITEM_STRAWBERRY_SEED:
        case ITEM_SPRING_ONION_SEED:
        case ITEM_POTATO_SEED:
        case ITEM_PUMPKIN_SEED:
            path = PATH_CROPS;
            source = SDL2pp::Rect(114, 18 + (item_id - ITEM_STRAWBERRY_SEED) * 32, 12,
                                  item_id == ITEM_POTATO_SEED ? 14 : 13);
            has_source_rect = true;
            break;

        // Obtener fruto de la cosecha
        case ITEM_STRAWBERRY:
        case ITEM_SPRING_ONION:
        case ITEM_POTATO:
        case ITEM_PUMPKIN:
            path = PATH_CROPS;
            source = SDL2pp::Rect(CROP_HARVEST_FRUIT_X + std::min<int>(quality, QUALITY_PERFECT) *
                                                                 CROP_SPRITE_WIDTH,
                                  16 + (item_id - ITEM_STRAWBERRY) * CROP_SPRITE_HEIGHT, 16, 16);
            has_source_rect = true;
            break;

        // Obtener minerales
        case ITEM_COAL:
            path = PATH_COAL;
            break;
        case ITEM_LAPISLAZULI:
            path = PATH_LAPISLAZULI;
            break;
        case ITEM_SILVER:
            path = PATH_SILVER;
            break;
        case ITEM_GOLD_ORE:
            path = PATH_GOLD;
            break;
        case ITEM_MILK:
            path = PATH_MILK;
            break;
        case ITEM_EGG:
            path = PATH_EGG;
            break;

        // Obtener productos animales
        default:
            path = PATH_TOOL + std::to_string(item_id) + ".png";
            break;
    }

    return {get_texture(path), source, has_source_rect};
}

std::shared_ptr<SDL2pp::Texture> TextureManager::get_recolored_texture(
        const std::string& path, const std::vector<ColorSwap>& swaps) {
    if (swaps.empty())
        return get_texture(path);
    std::string key = path;
    for (const ColorSwap& swap: swaps)
        key += "|" + std::to_string(swap.from.r) + "," + std::to_string(swap.from.g) + "," +
               std::to_string(swap.from.b) + ">" + std::to_string(swap.to.r) + "," +
               std::to_string(swap.to.g) + "," + std::to_string(swap.to.b);
    auto it = textures.find(key);
    if (it != textures.end())
        return it->second;

    SDL2pp::Surface loaded(IMG_Load(path.c_str()));
    SDL2pp::Surface surface = loaded.Convert(SDL_PIXELFORMAT_RGBA32);
    {
        SDL2pp::Surface::LockHandle lock = surface.Lock();
        auto* pixels = static_cast<uint32_t*>(lock.GetPixels());
        const int per_row = lock.GetPitch() / static_cast<int>(sizeof(uint32_t));
        const SDL_PixelFormat* format = &lock.GetFormat();
        for (int y = 0; y < surface.GetHeight(); y++) {
            for (int x = 0; x < surface.GetWidth(); x++) {
                uint32_t& pixel = pixels[y * per_row + x];
                uint8_t r, g, b, a;
                SDL_GetRGBA(pixel, format, &r, &g, &b, &a);
                for (const ColorSwap& swap: swaps) {
                    if (a > 0 && r == swap.from.r && g == swap.from.g && b == swap.from.b) {
                        pixel = SDL_MapRGBA(format, swap.to.r, swap.to.g, swap.to.b, a);
                        break;
                    }
                }
            }
        }
    }
    auto texture = std::make_shared<SDL2pp::Texture>(renderer, surface);
    textures[key] = texture;
    return texture;
}

std::shared_ptr<SDL2pp::Texture> TextureManager::get_silhouette_texture(const std::string& path) {
    const std::string key = path + "|silueta";
    auto it = textures.find(key);
    if (it != textures.end())
        return it->second;

    SDL2pp::Surface loaded(IMG_Load(path.c_str()));
    SDL2pp::Surface surface = loaded.Convert(SDL_PIXELFORMAT_RGBA32);
    {
        SDL2pp::Surface::LockHandle lock = surface.Lock();
        auto* pixels = static_cast<uint32_t*>(lock.GetPixels());
        const int per_row = lock.GetPitch() / static_cast<int>(sizeof(uint32_t));
        const SDL_PixelFormat* format = &lock.GetFormat();
        for (int y = 0; y < surface.GetHeight(); y++) {
            for (int x = 0; x < surface.GetWidth(); x++) {
                uint32_t& pixel = pixels[y * per_row + x];
                uint8_t r, g, b, a;
                SDL_GetRGBA(pixel, format, &r, &g, &b, &a);
                pixel = SDL_MapRGBA(format, 255, 255, 255, a);
            }
        }
    }
    auto texture = std::make_shared<SDL2pp::Texture>(renderer, surface);
    texture->SetBlendMode(SDL_BLENDMODE_BLEND);
    textures[key] = texture;
    return texture;
}

std::shared_ptr<SDL2pp::Texture> TextureManager::get_texture(const std::string& path) {
    auto it = textures.find(path);
    if (it != textures.end()) {
        return it->second;
    }

    SDL_Surface* loaded = IMG_Load(path.c_str());
    if (!loaded)
        throw std::runtime_error("No se pudo cargar la imagen " + path + ": " + IMG_GetError());
    auto surface = std::make_shared<SDL2pp::Surface>(loaded);
    auto nueva_textura = std::make_shared<SDL2pp::Texture>(renderer, *surface);

    textures[path] = nueva_textura;
    return nueva_textura;
}
