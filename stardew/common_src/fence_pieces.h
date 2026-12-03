#ifndef STARDEW_VALLEY_FENCE_PIECES_H
#define STARDEW_VALLEY_FENCE_PIECES_H

#include <cstdint>

#include "zone.h"

constexpr uint16_t FENCE_TILE_ID = 102;
constexpr uint16_t FENCE_POST_TILE_ID = 103;

enum class FencePiece {
    HORIZONTAL,
    VERTICAL,
    CORNER_DOWN_RIGHT,
    CORNER_DOWN_LEFT,
    CORNER_UP_RIGHT,
    CORNER_UP_LEFT,
    END_RIGHT,
    END_LEFT,
    ALONE,
};
constexpr int FENCE_PIECE_COUNT = 9;

struct SheetPoint {
    int x;
    int y;
};

class FencePieces {
public:
    static FencePiece piece_at(const Zone& zone, int x, int y);
    static SheetPoint origin(FencePiece piece);
};

#endif
