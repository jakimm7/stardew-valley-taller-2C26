#ifndef SDL_CONSTANTS_H
#define SDL_CONSTANTS_H

namespace SDL_Constants {
// Tamaño de pantalla
constexpr int WINDOW_WIDTH = 1200;
constexpr int WINDOW_HEIGHT = 720;

// Recorte (hardcodeado) para el orco
constexpr int TILE_SIZE = 32;
constexpr int SPRITE_SOURCE_X = 44;
constexpr int SPRITE_SOURCE_Y = 42;
constexpr int SPRITE_SOURCE_WIDTH = 22;
constexpr int SPRITE_SOURCE_HEIGHT = 15;
constexpr int SPRITE_DRAW_WIDTH = 96;
constexpr int SPRITE_DRAW_HEIGHT = 65;
constexpr int SPRITE_DRAW_OFFSET_Y = 15;
constexpr char BACKGROUND_PATH[] = "assets/img/Stardew-Valley-1.jpg";

// Calculo recorte de movimiento de jugador
constexpr uint16_t WINDOW_WIDTH_PIXELS = 1200;
constexpr uint16_t WINDOW_HEIGHT_PIXELS = 720;
constexpr uint16_t TILE_SIZE_PIXELS = 32;
constexpr uint16_t SPRITE_WIDTH_PIXELS = 96;
constexpr uint16_t SPRITE_HEIGHT_PIXELS = 65;
constexpr uint16_t SPRITE_OFFSET_Y_PIXELS = 15;
constexpr uint16_t MAX_POS_X =
    (WINDOW_WIDTH_PIXELS - SPRITE_WIDTH_PIXELS) / TILE_SIZE_PIXELS;
constexpr uint16_t MAX_POS_Y =
    (WINDOW_HEIGHT_PIXELS - SPRITE_OFFSET_Y_PIXELS - SPRITE_HEIGHT_PIXELS) /
    TILE_SIZE_PIXELS;

}  // namespace SDL_Constants

#endif  // SDL_CONSTANTS_H
