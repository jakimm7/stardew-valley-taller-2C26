#ifndef MAP_CONSTANTS_H
#define MAP_CONSTANTS_H

#include <cstdint>

namespace MapConstants {
constexpr uint16_t MAP_WIDTH = 2048;
constexpr uint16_t MAP_HEIGHT = 1664;
constexpr uint16_t PLAYER_WIDTH = 31;
constexpr uint16_t PLAYER_HEIGHT = 62;
constexpr uint16_t TILE_SIZE = 32;
constexpr uint16_t MAX_POS_X = MAP_WIDTH - PLAYER_WIDTH;
constexpr uint16_t MAX_POS_Y = MAP_HEIGHT - PLAYER_HEIGHT;
constexpr int FEET_HEIGHT = 12;
constexpr int FEET_INSET_X = 6;
}  // namespace MapConstants

#endif
