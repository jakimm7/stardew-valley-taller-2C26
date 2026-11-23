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
// Caja de los pies de un personaje: es lo que choca contra el mapa (servidor) y lo que decide si
// esta delante o detras de un edificio (cliente). Mas angosta que el sprite y en su parte de abajo.
constexpr int FEET_HEIGHT = 12;
constexpr int FEET_INSET_X = 6;
}  // namespace MapConstants

#endif
