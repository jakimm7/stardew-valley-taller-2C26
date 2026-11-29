#ifndef GAME_CURSOR_H
#define GAME_CURSOR_H

#include <memory>

#include <SDL2/SDL.h>  // Si no lo pongo no me corren las flags

#include "texture_manager.h"

class GameCursor {
private:
    using CursorPtr = std::unique_ptr<SDL_Cursor, decltype(&SDL_FreeCursor)>;

    CursorPtr arrow;
    CursorPtr hand;
    bool showing_hand = false;

    static CursorPtr load(const char* path, int hot_x, int hot_y);

public:
    GameCursor();

    void show_hand(bool hand_wanted);
};

#endif
