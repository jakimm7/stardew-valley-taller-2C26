#ifndef STARDEW_VALLEY_FENCE_PIECES_H
#define STARDEW_VALLEY_FENCE_PIECES_H

#include <array>
#include <cstdint>

#include "zone.h"

// Las vallas (objeto 102) se dibujan con la pieza de "Fence's copiar.png" que corresponde segun
// hacia donde haya otras vallas o postes (103): esquinas, tramos verticales y horizontales y
// extremos. La usan el juego y el editor para que se vean igual.
constexpr uint16_t FENCE_TILE_ID = 102;
constexpr uint16_t FENCE_POST_TILE_ID = 103;

enum class FencePiece {
    HORIZONTAL,
    VERTICAL,
    CORNER_DOWN_RIGHT,
    CORNER_DOWN_LEFT,
    CORNER_UP_RIGHT,
    CORNER_UP_LEFT,
    END_RIGHT,  // solo sigue hacia la derecha: es el extremo izquierdo
    END_LEFT,
    ALONE,
};
constexpr int FENCE_PIECE_COUNT = 9;

struct SheetPoint {
    int x;
    int y;
};

FencePiece fence_piece(const Zone& zone, int x, int y);
// Esquina superior izquierda de la pieza en la hoja (cada pieza mide 16x16).
SheetPoint fence_piece_origin(FencePiece piece);

#endif  // STARDEW_VALLEY_FENCE_PIECES_H
