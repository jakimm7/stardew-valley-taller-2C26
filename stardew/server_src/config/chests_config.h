#ifndef CHESTS_CONFIG_H
#define CHESTS_CONFIG_H

#include <cstdint>

// Cofres con oro de la mazmorra ([chests] en server.toml).
// Cada dia nuevo se reponen: aparecen `per_day` cofres en posiciones al azar dentro del area.
struct ChestsConfig {
    uint16_t per_day;   // cuantos cofres hay en la cueva cada dia
    uint16_t min_gold;  // oro minimo que da un cofre
    uint16_t max_gold;  // oro maximo que da un cofre
    uint16_t min_x;     // area de la cueva donde pueden aparecer (en px)
    uint16_t max_x;
    uint16_t min_y;
    uint16_t max_y;
};

// Cofres para guardar items que el jugador coloca en la granja ([storage_chests] en server.toml).
struct StorageChestsConfig {
    uint16_t slots;           // cuantos items distintos entran en un cofre
    uint16_t interact_range;  // a cuantos px del cofre hay que estar para usarlo
};

#endif
