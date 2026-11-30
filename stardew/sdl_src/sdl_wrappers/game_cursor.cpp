#include "game_cursor.h"

#include <SDL2/SDL_image.h>  // Se usa SDL2 para cargar imagenes con formato png
#include <SDL2pp/SDL2pp.hh>

#include "../sdl_constants.h"

using namespace SDL_Constants;

GameCursor::GameCursor():
        arrow(load(NORMAL_CURSOR_PATH, NORMAL_CURSOR_HOT_X, NORMAL_CURSOR_HOT_Y)),
        hand(load(HAND_CURSOR_PATH, HAND_CURSOR_HOT_X, HAND_CURSOR_HOT_Y)) {
    if (arrow)
        SDL_SetCursor(arrow.get());
}

GameCursor::CursorPtr GameCursor::load(const char* path, int hot_x, int hot_y) {
    SDL_Surface* image = IMG_Load(path);
    if (image == nullptr)
        return CursorPtr(nullptr, &SDL_FreeCursor);
    const SDL2pp::Surface surface(image);
    return CursorPtr(SDL_CreateColorCursor(surface.Get(), hot_x, hot_y), &SDL_FreeCursor);
}

void GameCursor::show_hand(bool hand_wanted) {
    if (hand_wanted == showing_hand)
        return;
    SDL_Cursor* wanted = hand_wanted ? hand.get() : arrow.get();
    if (wanted == nullptr)
        return;
    SDL_SetCursor(wanted);
    showing_hand = hand_wanted;
}
