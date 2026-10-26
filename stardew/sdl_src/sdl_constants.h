#ifndef SDL_CONSTANTS_H
#define SDL_CONSTANTS_H

namespace SDL_Constants {
// Tamaño de pantalla
constexpr int WINDOW_WIDTH = 1200;
constexpr int WINDOW_HEIGHT = 720;

// Recorte de la hoja de sprites de Clint: 4 columnas x 4 direcciones.
constexpr char CLINT_PATH[] = "assets/img/Market/NPCs/NPC_Clint.png";
constexpr int TILE_SIZE = 32;
constexpr int SPRITE_SOURCE_X = 0;
constexpr int SPRITE_SOURCE_WIDTH = 16;
constexpr int SPRITE_SOURCE_HEIGHT = 32;
constexpr int SPRITE_FRAME_HEIGHT = 32;
constexpr int SPRITE_DRAW_WIDTH = 48;
constexpr int SPRITE_DRAW_HEIGHT = 96;
constexpr int SPRITE_DRAW_OFFSET_Y = 0;

// Fondo
constexpr char BACKGROUND_PATH[] = "assets/img/background/Stardew-Valley-1.jpg";

// Calculo recorte de movimiento de jugador
constexpr uint16_t WINDOW_WIDTH_PIXELS = 1200;
constexpr uint16_t WINDOW_HEIGHT_PIXELS = 720;
constexpr uint16_t TILE_SIZE_PIXELS = 32;
constexpr uint16_t SPRITE_WIDTH_PIXELS = SPRITE_DRAW_WIDTH;
constexpr uint16_t SPRITE_HEIGHT_PIXELS = SPRITE_DRAW_HEIGHT;
constexpr uint16_t SPRITE_OFFSET_Y_PIXELS = SPRITE_DRAW_OFFSET_Y;
constexpr uint16_t MAX_POS_X =
    (WINDOW_WIDTH_PIXELS - SPRITE_WIDTH_PIXELS) / TILE_SIZE_PIXELS;
constexpr uint16_t MAX_POS_Y =
    (WINDOW_HEIGHT_PIXELS - SPRITE_OFFSET_Y_PIXELS - SPRITE_HEIGHT_PIXELS) /
    TILE_SIZE_PIXELS;

// Direcciones de movimiento
constexpr int DOWN_MOVEMENT = 0;
constexpr int RIGHT_MOVEMENT = 1;
constexpr int UP_MOVEMENT = 2;
constexpr int LEFT_MOVEMENT = 3;

// Direcciones de movimiento STRING
constexpr char DOWN_MOVEMENT_STR[] = "down";
constexpr char RIGHT_MOVEMENT_STR[] = "right";
constexpr char UP_MOVEMENT_STR[] = "up";
constexpr char LEFT_MOVEMENT_STR[] = "left";

}  // namespace SDL_Constants

#endif  // SDL_CONSTANTS_H
