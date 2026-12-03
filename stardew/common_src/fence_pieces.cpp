#include "fence_pieces.h"

namespace {
bool is_fence(const Zone& zone, int x, int y) {
    if (!zone.in_bounds(x, y))
        return false;
    const uint16_t object = zone.object_at(x, y);
    return object == FENCE_TILE_ID || object == FENCE_POST_TILE_ID;
}
}  // namespace

FencePiece FencePieces::piece_at(const Zone& zone, int x, int y) {
    const bool up = is_fence(zone, x, y - 1);
    const bool down = is_fence(zone, x, y + 1);
    const bool left = is_fence(zone, x - 1, y);
    const bool right = is_fence(zone, x + 1, y);

    if (left && right)
        return FencePiece::HORIZONTAL;
    if (down && right)
        return FencePiece::CORNER_DOWN_RIGHT;
    if (down && left)
        return FencePiece::CORNER_DOWN_LEFT;
    if (up && right)
        return FencePiece::CORNER_UP_RIGHT;
    if (up && left)
        return FencePiece::CORNER_UP_LEFT;
    if (up || down)
        return FencePiece::VERTICAL;
    if (right)
        return FencePiece::END_RIGHT;
    if (left)
        return FencePiece::END_LEFT;
    return FencePiece::ALONE;
}

SheetPoint FencePieces::origin(FencePiece piece) {
    switch (piece) {
        case FencePiece::HORIZONTAL:
            return {16, 32};
        case FencePiece::VERTICAL:
            return {0, 16};
        case FencePiece::CORNER_DOWN_RIGHT:
            return {0, 0};
        case FencePiece::CORNER_DOWN_LEFT:
            return {32, 0};
        case FencePiece::CORNER_UP_RIGHT:
            return {0, 32};
        case FencePiece::CORNER_UP_LEFT:
            return {32, 32};
        case FencePiece::END_RIGHT:
            return {16, 48};
        case FencePiece::END_LEFT:
            return {32, 48};
        case FencePiece::ALONE:
        default:
            return {16, 64};
    }
}
