#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../common_src/dtos.h"
#include "../../sdl_src/sdl_constants.h"

class GameState {
private:
    std::unordered_map<int, EntityRender> entities;
    GameTime time;
    std::mutex m;
    std::string direction_to_state(uint8_t direction);

public:
    // Actualiza el estado de una entity específica
    void update_entity(int id, int x, int y, uint8_t direction);

    // Actualiza la energía de una entity específica
    void update_entity_energy(int id, uint8_t energy);

    // Actualiza la salud de una entity específica
    void update_entity_health(int id, uint8_t health);

    // Actualiza el tiempo del juego
    void update_time(uint16_t day, uint8_t hour, uint8_t minute);

    // Devuelve una copia del tiempo del juego
    GameTime get_time();

    // Devuelve un mapa con las copias actuales de las entidades
    std::unordered_map<int, EntityRender> get_copy();

    // Actualiza el estado del mundo con la lista de entidades
    void update_world(const std::vector<EntityDTO>& world);
};

#endif
