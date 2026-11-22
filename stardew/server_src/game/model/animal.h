#ifndef __ANIMAL_H__
#define __ANIMAL_H__

#include <cstdint>
#include <functional>
#include <random>

#include "../../../common_src/dtos.h"
#include "../../config/animals_config.h"

// Animal de la granja. Cada `days_per_product` dias tiene su producto listo: la vaca espera a
// que la ordenen; la gallina pone el huevo sola (el mundo lo tira al piso como loot).
class Animal {
private:
    uint16_t id;
    uint8_t kind;  // ANIMAL_COW / ANIMAL_CHICKEN
    float x, y;
    uint16_t home_x, home_y;  // donde aparecio: deambula alrededor de aca
    float target_x, target_y;
    int wait_ticks;
    uint8_t direction;
    uint16_t days_since_product;
    bool product_ready;
    bool moved;  // true si cambio desde el ultimo ENTITY_UPDATE

    bool move_towards(float tx, float ty, float step);

public:
    Animal(uint16_t id, uint8_t kind, uint16_t x, uint16_t y);
    virtual ~Animal() = default;

    uint16_t get_id() const { return id; }
    uint8_t get_kind() const { return kind; }
    uint16_t get_x() const;
    uint16_t get_y() const;
    uint16_t get_days_since_product() const { return days_since_product; }
    bool is_product_ready() const { return product_ready; }

    // Item que produce (ITEM_MILK / ITEM_EGG) y cada cuantos dias.
    virtual uint16_t product_item() const = 0;
    virtual uint16_t days_per_product(const AnimalsConfig& cfg) const = 0;
    // true si el producto lo junta el jugador (ordenar); false si sale solo (huevo al piso).
    virtual bool needs_care() const = 0;

    // Empieza un dia. Devuelve true si hoy le toco tener el producto listo.
    bool advance_day(const AnimalsConfig& cfg);
    // El producto se junto (se ordeno la vaca o el huevo ya se tiro al piso).
    void collect();
    // Restaura el estado guardado.
    void restore(uint16_t days_since, bool ready);

    void wander(int ticks, std::mt19937& rng, const AnimalsConfig& cfg,
                const std::function<bool(int, int)>& can_stand);
    // Si el centro del animal esta a `range` px o menos de (px, py) en cada eje.
    bool is_near(int px, int py, int range) const;

    bool has_moved() const { return moved; }
    void clear_moved() { moved = false; }
    EntityDTO to_entity_dto() const;
};

#endif
