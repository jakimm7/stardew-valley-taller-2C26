#ifndef ANIMAL_FARM_H
#define ANIMAL_FARM_H

#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "../../../common_src/dtos.h"
#include "../../../common_src/zone.h"
#include "../../config/animals_config.h"
#include "../game_saver.h"

#include "animal.h"

// Lo que paso con los animales al empezar un dia.
struct AnimalsDayResult {
    std::vector<std::pair<uint16_t, uint16_t>> eggs;  // donde puso un huevo cada gallina (px)
    uint16_t cows_ready = 0;                           // vacas que quedaron listas hoy
};

// Todos los animales de la granja. Compartidos por todos los jugadores de la partida.
class AnimalFarm {
private:
    const AnimalsConfig& config;
    const Zone& farm_zone;  // del mapa: para que aparezcan en baldosas caminables
    std::vector<std::unique_ptr<Animal>> animals;
    uint16_t next_id = 0;
    bool changed = false;  // se compro/vendio/ordeno: hay que mandar el snapshot de la granja

    std::optional<std::pair<uint16_t, uint16_t>> random_free_position(std::mt19937& rng) const;
    void add(uint8_t kind, uint16_t x, uint16_t y);

public:
    AnimalFarm(const AnimalsConfig& config, const Zone& farm_zone);

    uint16_t count(uint8_t kind) const;
    uint16_t max(uint8_t kind) const;

    // Agrega hasta `quantity` animales en lugares al azar de la granja, sin pasar el tope.
    // Devuelve cuantos agrego.
    uint16_t buy(uint8_t kind, uint16_t quantity, std::mt19937& rng);
    // Saca hasta `quantity` animales de ese tipo. Devuelve cuantos saco.
    uint16_t sell(uint8_t kind, uint16_t quantity);

    void update(int ticks, std::mt19937& rng);
    AnimalsDayResult advance_day();

    // La vaca lista para ordenar mas cercana a (px, py), o nullptr si no hay ninguna a `range`.
    Animal* ready_cow_near(int px, int py, int range);

    std::vector<EntityDTO> to_entity_dtos() const;
    // Los animales que se movieron o cambiaron desde la ultima vez (para ENTITY_UPDATE).
    std::vector<EntityDTO> take_moved();
    // true (una sola vez) si hubo compras, ventas u ordenes desde la ultima consulta.
    bool take_changed();

    std::vector<AnimalSave> to_save() const;
    void load(const std::vector<AnimalSave>& saved);
};

#endif
