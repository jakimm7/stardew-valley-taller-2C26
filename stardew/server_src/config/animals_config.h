#ifndef ANIMALS_CONFIG_H
#define ANIMALS_CONFIG_H

#include <cstdint>

// Animales de la granja ([animals] en server.toml). Los precios de compra/venta del animal
// y de sus productos estan en [prices] (cow, chicken, milk, egg).
struct AnimalsConfig {
    uint16_t cow_max;                  // tope de vacas por granja
    uint16_t chicken_max;              // tope de gallinas por granja
    uint16_t cow_days_per_product;     // cada cuantos dias una vaca esta lista para ordenar
    uint16_t chicken_days_per_product; // cada cuantos dias una gallina pone un huevo
    uint16_t milking_energy_cost;      // energia que gasta ordenar
    uint16_t milk_range;               // a cuantos px de la baldosa de adelante tiene que estar la vaca
    float wander_speed;                // px por tick
    float wander_radius;               // cuanto se alejan de donde aparecieron
    int wander_min_wait_ticks;
    int wander_max_wait_ticks;
};

#endif
